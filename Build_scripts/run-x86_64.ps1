# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Starts Pivnicek 2.0 on the Android emulator.

.DESCRIPTION
    Launches the installed application (see install-x86_64.ps1). If it is already running it is brought to the
    front; use -Restart to stop it first and start it from scratch.

    The emulator (or device) must already be running. If more devices are connected, an emulator is preferred;
    use -Serial to choose one.

.EXAMPLE
    .\Build_scripts\run-x86_64.ps1

.EXAMPLE
    .\Build_scripts\run-x86_64.ps1 -Restart -Logcat
    Start from scratch and show the log of the application (Ctrl+C to stop).
#>
[CmdletBinding()]
param(
    [string]$AndroidSdk = (Join-Path $HOME 'AppData\Local\Android\Sdk'),
    [string]$AdbExe = (Join-Path $AndroidSdk 'platform-tools\adb.exe'),
    # adb serial of the target, e.g. emulator-5554; by default the first emulator
    [string]$Serial,
    [string]$PackageName = 'cz.prokopbocek.pivnicek2',
    [string]$ActivityName = 'org.qtproject.qt.android.bindings.QtActivity',

    # Stop the application first, so that it starts from scratch
    [switch]$Restart,
    # After starting, show the log of the application until Ctrl+C
    [switch]$Logcat,
    # Print the commands instead of running them
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $AdbExe)) {
    throw "adb not found: $AdbExe (use -AndroidSdk or -AdbExe to point to the right location)"
}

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
Write-Host "Target: $target"

if ($Restart) {
    Invoke-Adb @('-s', $target, 'shell', 'am', 'force-stop', $PackageName)
}
Invoke-Adb @('-s', $target, 'shell', 'am', 'start', '-n', "$PackageName/$ActivityName")

if ($Logcat) {
    Start-Sleep -Seconds 2
    # Only the messages of the application's process
    $processId = if ($DryRun) { '<pid>' } else { (& $AdbExe -s $target shell pidof $PackageName | Out-String).Trim() }
    if (-not $processId) { throw "The application is not running (it may have crashed): see 'adb logcat'" }
    Invoke-Adb @('-s', $target, 'logcat', '--pid', $processId)
}
