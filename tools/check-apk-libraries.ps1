# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Audits a built Android package (.apk / .aab) for the free Qt licence (SPEC.MD, section 2.5).

.DESCRIPTION
    - Lists the native libraries (lib/<abi>/lib*.so) and fails on every library that is on the deny list or is not
      on the allow-list (tools\qt-module-allowlist.txt). In particular a GPL-only Qt library such as
      libQt6Quick3DUtils, or one of the QML debugging plugins, makes the audit fail.
    - For an .apk it also lists the permissions with "aapt2 dump permissions" and fails on a permission that is not
      allowed (the application needs none). This is skipped for an .aab (aapt2 cannot read it).

    A Debug package fails the audit on purpose (it contains the QML debugging plugins): Debug packages must never
    be distributed.

.EXAMPLE
    .\tools\check-apk-libraries.ps1 -Package bin\Release-android_arm64_v8a\android-build-release-unsigned.apk

.EXAMPLE
    .\tools\check-apk-libraries.ps1 -Package a.apk, b.aab -SkipPermissions
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position = 0)]
    [string[]]$Package,

    [string]$AllowList,

    [string]$AndroidSdk = (Join-Path $HOME 'AppData\Local\Android\Sdk'),
    [string]$BuildToolsVersion = '37.0.0',
    [string]$Aapt2Exe = (Join-Path $AndroidSdk "build-tools\$BuildToolsVersion\aapt2.exe"),

    # Do not check the permissions (the libraries are always checked)
    [switch]$SkipPermissions
)

$ErrorActionPreference = 'Stop'

# ($PSScriptRoot is not reliable inside the param() block, so the default is resolved here)
if (-not $AllowList) { $AllowList = Join-Path $PSScriptRoot 'qt-module-allowlist.txt' }

function Read-AllowList([string]$Path) {
    if (-not (Test-Path $Path)) { throw "Allow-list not found: $Path" }
    $entries = @{ component = @(); library = @(); permission = @(); deny = @() }
    foreach ($line in Get-Content $Path -Encoding UTF8) {
        $text = $line.Trim()
        if ($text -eq '' -or $text.StartsWith('#')) { continue }
        $kind, $pattern = $text -split '\s+', 2
        if (-not $entries.ContainsKey($kind) -or -not $pattern) { throw "Bad line in ${Path}: $line" }
        $entries[$kind] += $pattern.Trim()
    }
    $entries
}

function Test-Match([string]$Name, [string[]]$Patterns) {
    foreach ($pattern in $Patterns) { if ($Name -like $pattern) { return $true } }
    $false
}

# "lib/arm64-v8a/libQt6Core_arm64-v8a.so" -> "Qt6Core";  "libc++_shared.so" -> "c++_shared"
function Get-LibraryName([string]$EntryName) {
    $file = [System.IO.Path]::GetFileName($EntryName)
    if ($file -match '^lib(.+?)(?:_(?:arm64-v8a|armeabi-v7a|x86_64|x86))?\.so$') { return $Matches[1] }
    $null
}

# Native libraries in the package: lib/<abi>/lib*.so (an .aab has them under base/lib/<abi>/)
function Get-PackageLibraries([string]$Path) {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $zip = [System.IO.Compression.ZipFile]::OpenRead((Resolve-Path $Path).Path)
    try {
        $zip.Entries | Where-Object { $_.FullName -match '(^|/)lib/[^/]+/lib[^/]+\.so$' } | ForEach-Object { $_.FullName }
    }
    finally { $zip.Dispose() }
}

# Parses the output of "aapt2 dump permissions": uses-permission: name='android.permission.INTERNET'
function Get-PermissionNames([string[]]$AaptOutput) {
    foreach ($line in $AaptOutput) {
        if ($line -match "^uses-permission(?:-sdk-23)?: name='([^']+)'") { $Matches[1] }
    }
}

$allow = Read-AllowList $AllowList
$failures = @()

foreach ($path in $Package) {
    if (-not (Test-Path $path)) { throw "Package not found: $path" }
    Write-Host "Auditing $path" -ForegroundColor Cyan

    $libraries = @(Get-PackageLibraries $path)
    Write-Host "  $($libraries.Count) native libraries"
    foreach ($entry in $libraries) {
        $name = Get-LibraryName $entry
        if (-not $name) { $failures += "${path}: cannot read the library name of $entry"; continue }
        if (Test-Match $name $allow.deny) {
            $failures += "${path}: FORBIDDEN library $entry (matches the deny list)"
        }
        elseif (-not (Test-Match $name $allow.library)) {
            $failures += "${path}: library $entry is not on the allow-list (check its licence, then add it to $AllowList)"
        }
    }

    if ($SkipPermissions) {
        Write-Host "  permissions: skipped"
    }
    elseif ($path -like '*.aab') {
        Write-Host "  permissions: skipped for an .aab (aapt2 cannot read it); audit the .apk"
    }
    else {
        if (-not (Test-Path $Aapt2Exe)) {
            throw "aapt2 not found: $Aapt2Exe (use -AndroidSdk / -BuildToolsVersion / -Aapt2Exe, or -SkipPermissions)"
        }
        $aaptOutput = @(& $Aapt2Exe dump permissions (Resolve-Path $path).Path)
        # The output always starts with the "package: <name>" line; nothing means aapt2 did not run properly, and an
        # audit that sees no permissions must not pass for that reason
        if (-not ($aaptOutput -match '^package:')) {
            throw "aapt2 printed no manifest data for $path; the permissions could not be audited (use -SkipPermissions only after checking them by hand)"
        }
        $permissions = @(Get-PermissionNames $aaptOutput)
        Write-Host "  permissions: $(if ($permissions) { $permissions -join ', ' } else { '(none)' })"
        foreach ($permission in $permissions) {
            if (-not (Test-Match $permission $allow.permission)) {
                $failures += "${path}: permission $permission is not allowed"
            }
        }
    }
}

if ($failures) {
    $failures | ForEach-Object { Write-Host "  FAIL: $_" -ForegroundColor Red }
    throw "Licence audit failed: $($failures.Count) problem(s). A Debug package always fails; distribute Release packages only."
}
Write-Host "Licence audit passed." -ForegroundColor Green
