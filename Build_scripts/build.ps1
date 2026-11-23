# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Builds Pivnicek 2.0 for a given configuration and toolset.

.DESCRIPTION
    Build tree:   tmp/<Configuration>-<Toolset>
    Output files: bin/<Configuration>-<Toolset>

    <Toolset> is the name of the Qt kit directory under <QtRoot>\<QtVersion>, e.g.
    android_x86_64 (emulator), android_arm64_v8a (real phones) or mingw_64 (desktop, for unit tests).

    All tool locations are parameters; the defaults match the development machine.

.EXAMPLE
    .\Build_scripts\build.ps1
    Debug build for the emulator (android_x86_64) -> bin\Debug-android_x86_64

.EXAMPLE
    .\Build_scripts\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab
    Release APK + AAB for real phones -> bin\Release-android_arm64_v8a (unsigned)

.EXAMPLE
    .\Build_scripts\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab -KeystorePath D:\keys\pivnicek-release.jks -KeyAlias pivnicek -CheckLicenses
    Signed release APK + AAB (the keystore stays outside the repository; the passwords are asked for, or taken from
    QT_ANDROID_KEYSTORE_STORE_PASS / QT_ANDROID_KEYSTORE_KEY_PASS) and the licence audit of the result

.EXAMPLE
    .\Build_scripts\build.ps1 -Toolset mingw_64 -Test
    Desktop build of the app and the unit tests, then runs the tests (ctest).

.EXAMPLE
    .\Build_scripts\build.ps1 -QtRoot D:\Qt -AndroidSdk D:\Android\Sdk -JavaHome 'C:\Java\jdk-17'
    Build with tools in non-default locations.
#>
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    # Qt kit directory name, e.g. android_x86_64, android_arm64_v8a, mingw_64
    [string]$Toolset = 'android_x86_64',

    # Project root; defaults to the parent of this script's folder
    [string]$SourceDir,

    [string]$QtRoot = 'C:\Qt',
    [string]$QtVersion = '6.12.0',
    # Qt kit used for host tools (moc, rcc, qmlcachegen...) when cross-compiling for Android
    [string]$QtHostToolset = 'mingw_64',

    [string]$CMakeExe = (Join-Path $QtRoot 'Tools\CMake_64\bin\cmake.exe'),
    [string]$NinjaExe = (Join-Path $QtRoot 'Tools\Ninja\ninja.exe'),
    # Compiler used for desktop (non-Android) toolsets
    [string]$MinGwRoot = (Join-Path $QtRoot 'Tools\mingw1310_64'),

    [string]$AndroidSdk = (Join-Path $HOME 'AppData\Local\Android\Sdk'),
    # NDK that Qt 6.12 was built with (r27c)
    [string]$AndroidNdk = (Join-Path $AndroidSdk 'ndk\27.2.12479018'),
    [string]$JavaHome = 'C:\Program Files\Android\Android Studio\jbr',

    # Android only: also build the .aab bundle (for Google Play)
    [switch]$Aab,
    # Desktop toolsets only: run the unit tests (ctest) after the build
    [switch]$Test,
    # Android Release only: sign the .apk / .aab with this keystore (keep it OUTSIDE the repository, MD files/MILESTONES.md milestone 36).
    # The passwords are read from QT_ANDROID_KEYSTORE_STORE_PASS / QT_ANDROID_KEYSTORE_KEY_PASS or asked for; they are
    # never put on the command line, in the build tree or in a log.
    [string]$KeystorePath,
    [string]$KeyAlias,
    # Android only: audit the built package for the free Qt licence (tools\check-apk-libraries.ps1, MD files/LICENSING.md 2.5.2).
    # A Debug package fails the audit on purpose: Debug packages must never be distributed.
    [switch]$CheckLicenses,
    # Delete the build tree (tmp/<Configuration>-<Toolset>) before building
    [switch]$Clean,
    # Print the commands instead of running them
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

$isAndroid = $Toolset -like 'android_*'
$name = "$Configuration-$Toolset"
# ($PSScriptRoot is not reliable inside the param() block, so the default is resolved here)
if (-not $SourceDir) { $SourceDir = Split-Path $PSScriptRoot -Parent }
$SourceDir = (Resolve-Path $SourceDir).Path
$buildDir = Join-Path $SourceDir "tmp\$name"
$binDir = Join-Path $SourceDir "bin\$name"
$qtDir = Join-Path $QtRoot "$QtVersion\$Toolset"
$qtHostDir = Join-Path $QtRoot "$QtVersion\$QtHostToolset"

function ConvertTo-CMakePath([string]$Path) { $Path.Replace('\', '/') }

function Assert-Path([string]$Path, [string]$What, [string]$Parameter) {
    if (-not (Test-Path $Path)) {
        throw "$What not found: $Path (use -$Parameter to point to the right location)"
    }
}

function Invoke-Native([string]$Exe, [string[]]$Arguments) {
    $display = ($Arguments | ForEach-Object { if ($_ -match '\s') { "`"$_`"" } else { $_ } }) -join ' '
    Write-Host ">> $Exe $display" -ForegroundColor Cyan
    if ($DryRun) { return }
    & $Exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Exe failed with exit code $LASTEXITCODE" }
}

# --- Validate the environment ------------------------------------------------
Assert-Path (Join-Path $SourceDir 'CMakeLists.txt') 'CMakeLists.txt' 'SourceDir'
Assert-Path $CMakeExe 'CMake' 'CMakeExe'
Assert-Path $NinjaExe 'Ninja' 'NinjaExe'
Assert-Path $qtDir "Qt kit '$Toolset'" 'Toolset/-QtRoot/-QtVersion'
if ($Test -and $isAndroid) {
    throw "-Test works only with desktop toolsets such as mingw_64 (the unit tests are not built for Android)"
}
if ($CheckLicenses -and -not $isAndroid) {
    throw "-CheckLicenses works only with Android toolsets (it audits the .apk / .aab)"
}

$sign = [bool]$KeystorePath
if ($sign) {
    if (-not $isAndroid -or $Configuration -ne 'Release') { throw "-KeystorePath works only with a Release build for an Android toolset" }
    if (-not $KeyAlias) { throw "-KeystorePath needs -KeyAlias" }
    Assert-Path $KeystorePath 'Keystore' 'KeystorePath'
    $KeystorePath = (Resolve-Path $KeystorePath).Path
    if ($KeystorePath.StartsWith($SourceDir, [System.StringComparison]::OrdinalIgnoreCase)) {
        throw "The release keystore must be stored outside the repository ($SourceDir)"
    }
}

if ($isAndroid) {
    Assert-Path $qtHostDir "Qt host kit '$QtHostToolset'" 'QtHostToolset'
    Assert-Path $AndroidSdk 'Android SDK' 'AndroidSdk'
    Assert-Path (Join-Path $AndroidNdk 'build\cmake\android.toolchain.cmake') 'Android NDK' 'AndroidNdk'
    Assert-Path (Join-Path $JavaHome 'bin\java.exe') 'JDK' 'JavaHome'
    $env:JAVA_HOME = $JavaHome
    $env:ANDROID_SDK_ROOT = $AndroidSdk
    $env:ANDROID_NDK_ROOT = $AndroidNdk
    if ($sign) {
        function Read-Secret([string]$Prompt) {
            $secure = Read-Host $Prompt -AsSecureString
            [System.Net.NetworkCredential]::new('', $secure).Password
        }
        if (-not $env:QT_ANDROID_KEYSTORE_STORE_PASS) { $env:QT_ANDROID_KEYSTORE_STORE_PASS = Read-Secret 'Keystore password' }
        if (-not $env:QT_ANDROID_KEYSTORE_KEY_PASS) { $env:QT_ANDROID_KEYSTORE_KEY_PASS = $env:QT_ANDROID_KEYSTORE_STORE_PASS }
        $env:QT_ANDROID_KEYSTORE_PATH = $KeystorePath
        $env:QT_ANDROID_KEYSTORE_ALIAS = $KeyAlias

        # Fail fast: a wrong password or alias would otherwise surface only after the whole build, in apksigner.
        # (the password is passed to keytool through the environment, never on the command line)
        $keytool = Join-Path $JavaHome 'bin\keytool.exe'
        Assert-Path $keytool 'keytool' 'JavaHome'
        if (-not $DryRun) {
            $previousPreference = $ErrorActionPreference
            $ErrorActionPreference = 'Continue'   # keytool warnings on stderr must not become terminating errors
            $keytoolOutput = & $keytool -list -keystore $KeystorePath -storepass:env QT_ANDROID_KEYSTORE_STORE_PASS 2>&1 | ForEach-Object { "$_" }
            $keytoolExit = $LASTEXITCODE
            $ErrorActionPreference = $previousPreference
            if ($keytoolExit -ne 0) {
                throw "Cannot open keystore $KeystorePath (wrong password?): $($keytoolOutput -join ' ')"
            }
            $entries = @($keytoolOutput | ForEach-Object {
                if ($_ -match '^(?<alias>.+?), .+, (?<type>PrivateKeyEntry|trustedCertEntry|SecretKeyEntry)\b') {
                    [pscustomobject]@{ Alias = $Matches.alias; Type = $Matches.type }
                }
            })
            $keyEntries = @($entries | Where-Object Type -eq 'PrivateKeyEntry')
            if (-not ($keyEntries | Where-Object { $_.Alias -ieq $KeyAlias })) {
                $found = if ($entries) { ($entries | ForEach-Object { "$($_.Alias) ($($_.Type))" }) -join ', ' } else { '(none)' }
                throw "Keystore $KeystorePath has no private key with alias '$KeyAlias' (-KeyAlias). Entries found: $found"
            }
        }
    }
}
else {
    Assert-Path (Join-Path $MinGwRoot 'bin\g++.exe') 'MinGW' 'MinGwRoot'
    $env:PATH = "$(Join-Path $MinGwRoot 'bin');$(Join-Path $qtDir 'bin');$env:PATH"
}
$env:PATH = "$(Split-Path $NinjaExe);$(Split-Path $CMakeExe);$env:PATH"

# --- Configure ---------------------------------------------------------------
if ($Clean -and (Test-Path $buildDir)) {
    Write-Host "Removing $buildDir"
    if (-not $DryRun) { Remove-Item $buildDir -Recurse -Force }
}

$configureArgs = @(
    '-S', (ConvertTo-CMakePath $SourceDir),
    '-B', (ConvertTo-CMakePath $buildDir),
    '-G', 'Ninja',
    "-DCMAKE_BUILD_TYPE=$Configuration",
    "-DCMAKE_MAKE_PROGRAM=$(ConvertTo-CMakePath $NinjaExe)",
    "-DCMAKE_PREFIX_PATH=$(ConvertTo-CMakePath $qtDir)"
)
if ($isAndroid) {
    $configureArgs += @(
        "-DCMAKE_TOOLCHAIN_FILE=$(ConvertTo-CMakePath (Join-Path $qtDir 'lib\cmake\Qt6\qt.toolchain.cmake'))",
        "-DQT_HOST_PATH=$(ConvertTo-CMakePath $qtHostDir)",
        "-DANDROID_SDK_ROOT=$(ConvertTo-CMakePath $AndroidSdk)",
        "-DANDROID_NDK_ROOT=$(ConvertTo-CMakePath $AndroidNdk)",
        '-DQT_NO_GLOBAL_APK_TARGET_PART_OF_ALL=ON'
    )
    if ($sign) { $configureArgs += @('-DQT_ANDROID_SIGN_APK=ON', '-DQT_ANDROID_SIGN_AAB=ON') }
}
else {
    $configureArgs += @(
        "-DCMAKE_C_COMPILER=$(ConvertTo-CMakePath (Join-Path $MinGwRoot 'bin\gcc.exe'))",
        "-DCMAKE_CXX_COMPILER=$(ConvertTo-CMakePath (Join-Path $MinGwRoot 'bin\g++.exe'))"
    )
}
Invoke-Native $CMakeExe $configureArgs

# --- Build -------------------------------------------------------------------
Invoke-Native $CMakeExe @('--build', $buildDir)
if ($isAndroid) {
    Invoke-Native $CMakeExe @('--build', $buildDir, '--target', 'apk')
    if ($Aab) { Invoke-Native $CMakeExe @('--build', $buildDir, '--target', 'aab') }
}
if ($Test) {
    Invoke-Native (Join-Path (Split-Path $CMakeExe) 'ctest.exe') @('--test-dir', $buildDir, '--output-on-failure')
}

# --- Copy the results to bin/<Configuration>-<Toolset> -------------------------
Write-Host "Copying results to $binDir" -ForegroundColor Cyan
if ($DryRun) { return }

if (Test-Path $binDir) { Remove-Item $binDir -Recurse -Force }
New-Item -ItemType Directory -Path $binDir | Out-Null

if ($isAndroid) {
    # Gradle writes outputs/apk/<config>/*.apk and outputs/bundle/<config>/*.aab; the aab target may also
    # produce the other configuration, so take only the one being built.
    $configDir = $Configuration.ToLower()
    $packages = Get-ChildItem (Join-Path $buildDir 'android-build*') -Recurse -Include '*.apk', '*.aab' -ErrorAction SilentlyContinue |
        Where-Object { $_.FullName -match "\\build\\outputs\\(apk|bundle)\\$configDir\\" }
    # A signed build must not leave the unsigned package next to the signed one (it could be distributed by mistake)
    if ($sign) { $packages = $packages | Where-Object { $_.Name -notlike '*-unsigned.apk' } }
    if (-not $packages) { throw "No .apk/.aab found under $buildDir" }
    $packages | Copy-Item -Destination $binDir
}
else {
    $executables = Get-ChildItem $buildDir -Filter '*.exe' -File | Where-Object { $_.Name -notlike 'tst_*' }
    if (-not $executables) { throw "No executables found in $buildDir" }
    $executables | Copy-Item -Destination $binDir
    $windeployqt = Join-Path $qtDir 'bin\windeployqt6.exe'
    foreach ($exe in Get-ChildItem $binDir -Filter '*.exe') {
        if (Test-Path $windeployqt) { & $windeployqt --no-translations $exe.FullName | Out-Null }
    }
}

Get-ChildItem $binDir -Recurse -File | Where-Object { $_.Extension -in '.apk', '.aab', '.exe' } |
    ForEach-Object { Write-Host "  $($_.FullName)" -ForegroundColor Green }

# --- Licence audit of the packages that were just built (MD files/LICENSING.md 2.5.2) ---------
if ($CheckLicenses) {
    $audited = @(Get-ChildItem $binDir -File | Where-Object { $_.Extension -in '.apk', '.aab' } | ForEach-Object { $_.FullName })
    $checkScript = Join-Path $SourceDir 'tools\check-apk-libraries.ps1'
    Write-Host ">> $checkScript $($audited -join ', ')" -ForegroundColor Cyan
    & $checkScript -Package $audited -AndroidSdk $AndroidSdk
}
