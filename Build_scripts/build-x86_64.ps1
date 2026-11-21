# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Builds Pivnicek 2.0 for the Android emulator (x86_64).

.DESCRIPTION
    Wrapper around build.ps1 with -Toolset android_x86_64. All other arguments (-Configuration, -Aab,
    -Clean, -DryRun, tool locations...) are passed through unchanged.
    Result: bin/<Configuration>-android_x86_64

.EXAMPLE
    .\Build_scripts\build-x86_64.ps1
    .\Build_scripts\build-x86_64.ps1 -Configuration Release -Clean
#>
& (Join-Path $PSScriptRoot 'build.ps1') -Toolset android_x86_64 @args
exit $LASTEXITCODE
