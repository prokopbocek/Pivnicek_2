# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Builds Pivnicek 2.0 for real phones (Android arm64-v8a).

.DESCRIPTION
    Wrapper around build.ps1 with -Toolset android_arm64_v8a. All other arguments (-Configuration, -Aab,
    -Clean, -DryRun, tool locations...) are passed through unchanged.
    Result: bin/<Configuration>-android_arm64_v8a

.EXAMPLE
    .\Build_scripts\build-arm64.ps1
    .\Build_scripts\build-arm64.ps1 -Configuration Release -Aab
#>
& (Join-Path $PSScriptRoot 'build.ps1') -Toolset android_arm64_v8a @args
exit $LASTEXITCODE
