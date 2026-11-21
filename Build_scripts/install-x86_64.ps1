# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Reinstalls the x86_64 build of Pivnicek 2.0 on the Android emulator.

.DESCRIPTION
    Installs bin/<Configuration>-android_x86_64/android-build-<configuration>.apk (produced by build-x86_64.ps1)
    over the installed application with "adb install -r". The data of the application (configured items and the
    check) is kept, unless -Clean is given.

    The emulator (or device) must already be running. If more devices are connected, an emulator is preferred;
    use -Serial to choose one.

.EXAMPLE
    .\Build_scripts\install-x86_64.ps1
    Reinstall the Debug build and keep the data.

.EXAMPLE
    .\Build_scripts\install-x86_64.ps1 -Clean
    Uninstall first (this deletes the data of the application), then install.

.EXAMPLE
    .\Build_scripts\install-x86_64.ps1 -AndroidSdk D:\Android\Sdk -Serial emulator-5556
#>
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    # Package to install; defaults to bin/<Configuration>-android_x86_64/*.apk
    [string]$Apk,

    [string]$AndroidSdk = (Join-Path $HOME 'AppData\Local\Android\Sdk'),
    [string]$AdbExe = (Join-Path $AndroidSdk 'platform-tools\adb.exe'),
    # adb serial of the target, e.g. emulator-5554; by default the first emulator
    [string]$Serial,
    [string]$PackageName = 'cz.prokopbocek.pivnicek2',

    # Uninstall the application first, which also deletes its data
    [switch]$Clean,
    # Print the commands instead of running them
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $AdbExe)) {
    throw "adb not found: $AdbExe (use -AndroidSdk or -AdbExe to point to the right location)"
}

# ($PSScriptRoot is not reliable inside the param() block, so the default is resolved here)
if (-not $Apk) {
    $projectRoot = Split-Path $PSScriptRoot -Parent
    $apkDir = Join-Path $projectRoot "bin\$Configuration-android_x86_64"
    $found = @(Get-ChildItem $apkDir -Filter '*.apk' -ErrorAction SilentlyContinue)
    if ($found.Count -eq 0) {
        throw "No .apk found in $apkDir. Build it first: .\Build_scripts\build-x86_64.ps1 -Configuration $Configuration"
    }
    $Apk = $found[0].FullName
}
if (-not (Test-Path $Apk)) { throw "Package not found: $Apk" }

function Get-AdbTarget {
    if ($Serial) { return $Serial }
    $serials = @(& $AdbExe devices | ForEach-Object { if ($_ -match '^(\S+)\s+device$') { $Matches[1] } })
    if ($serials.Count -eq 0) {
        throw "No running emulator or device found. Start the emulator (e.g. Medium_Phone_API_37.0 in Android Studio's Device Manager) and try again."
    }
    $emulator = $serials | Where-Object { $_ -like 'emulator-*' } | Select-Object -First 1
    if ($emulator) { return $emulator }
    return $serials[0]
}

function Invoke-Adb([string[]]$Arguments) {
    $display = ($Arguments | ForEach-Object { if ($_ -match '\s') { "`"$_`"" } else { $_ } }) -join ' '
    Write-Host ">> adb $display" -ForegroundColor Cyan
    if ($DryRun) { return }
    & $AdbExe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "adb failed with exit code $LASTEXITCODE" }
}

$target = if ($DryRun) { if ($Serial) { $Serial } else { 'emulator-5554' } } else { Get-AdbTarget }
Write-Host "Target: $target, package: $Apk"

if ($Clean) {
    # "adb uninstall" fails when the application is not installed, which is fine here
    Write-Host ">> adb -s $target uninstall $PackageName" -ForegroundColor Cyan
    if (-not $DryRun) { & $AdbExe -s $target uninstall $PackageName | Out-Host }
}
Invoke-Adb @('-s', $target, 'install', '-r', $Apk)
