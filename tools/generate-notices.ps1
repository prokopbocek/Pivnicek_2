# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

<#
.SYNOPSIS
    Generates LICENSES\THIRD_PARTY_NOTICES.txt (SPEC.MD, section 2.5.1 rule 7).

.DESCRIPTION
    The notices of the third-party code that is part of the Qt modules used by the application, and of the C++
    runtime, with the full text of every licence that is involved.

    Sources:
    - the SPDX / SBOM files that Qt installs (<Qt kit>\sbom\<module>-<version>.spdx.json): the bundled third-party
      components with their version, licence expression and copyright text; the texts of the non-standard licences;
    - the SPDX licence list (https://github.com/spdx/license-list-data) for the texts of the standard licences
      (downloaded once into -CacheDir; this is the only step that needs the network);
    - the LLVM libc++ that the package contains (libc++_shared.so), described by hand.

    The result is committed to the repository; run the script again only when the Qt version or the list of the Qt
    modules changes.

.EXAMPLE
    .\tools\generate-notices.ps1
#>
[CmdletBinding()]
param(
    [string]$QtRoot = 'C:\Qt',
    [string]$QtVersion = '6.12.0',
    [string]$QtKit = 'android_arm64_v8a',
    [string]$SbomDir = (Join-Path $QtRoot "$QtVersion\$QtKit\sbom"),
    # The Qt modules that the application uses (qtbase: Core, Gui, Network, OpenGl, Sql; qtdeclarative: Qml, Quick,
    # Quick Controls 2; qtsvg: Svg)
    [string[]]$Modules = @('qtbase', 'qtdeclarative', 'qtsvg'),
    [string]$NdkRevision = '27.2.12479018 (r27c)',
    [string]$Output,
    [string]$CacheDir
)

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

# ($PSScriptRoot is not reliable inside the param() block, so the defaults are resolved here)
$repository = Split-Path $PSScriptRoot -Parent
if (-not $Output) { $Output = Join-Path $repository 'LICENSES\THIRD_PARTY_NOTICES.txt' }
if (-not $CacheDir) { $CacheDir = Join-Path $PSScriptRoot '.spdx-cache' }
New-Item -ItemType Directory -Force -Path $CacheDir | Out-Null

$spdxTextUrl = 'https://raw.githubusercontent.com/spdx/license-list-data/main/text/{0}.txt'

# --- 1. The third-party components of the Qt modules --------------------------------------------------------------
$components = [ordered]@{}   # key: licence + copyright (the same code is listed twice: "Bundled*" and "*Private")
$extractedTexts = @{}        # LicenseRef-... -> text

foreach ($module in $Modules) {
    $file = Join-Path $SbomDir "$module-$QtVersion.spdx.json"
    if (-not (Test-Path $file)) { throw "SBOM not found: $file (use -SbomDir / -QtVersion / -QtKit)" }
    $sbom = Get-Content $file -Raw -Encoding UTF8 | ConvertFrom-Json

    foreach ($info in $sbom.hasExtractedLicensingInfos) { $extractedTexts[$info.licenseId] = $info.extractedText }

    foreach ($package in $sbom.packages) {
        $name = $package.name
        $isThirdParty = ($name -match '^Bundled' -or $name -match '_Attribution_') -and $name -notmatch 'Private'
        if (-not $isThirdParty) { continue }
        if ($package.licenseConcluded -in @('NOASSERTION', 'NONE', $null)) { continue }

        $copyright = ($package.copyrightText -replace "`r", '').Trim()
        $key = "$($package.licenseConcluded)|$copyright"
        if ($components.Contains($key)) { continue }

        # "Core_Attribution_tinycbor" -> "tinycbor", "BundledFreetype" -> "Freetype"
        $display = $name -replace '^.*_Attribution_', '' -replace '^Bundled', ''
        $components[$key] = [pscustomobject]@{
            Name      = $display
            Module    = $module
            Version   = $package.versionInfo
            License   = $package.licenseConcluded
            Copyright = $copyright
        }
    }
}

# The C++ runtime inside the package (libc++_shared.so from the Android NDK)
$libcxx = [pscustomobject]@{
    Name      = 'LLVM libc++ (libc++_shared.so)'
    Module    = 'Android NDK'
    Version   = "NDK $NdkRevision"
    License   = 'Apache-2.0 WITH LLVM-exception'
    Copyright = "Copyright (c) The LLVM Project contributors.`nPart of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions. See https://llvm.org/LICENSE.txt"
}
# The handwriting font of the total of the beer check (resources/fonts, SPEC.MD 3.17 point 9); its licence text is the
# file LICENSES\OFL-1.1.txt (with the copyright line of the author), read from the repository
$font = [pscustomobject]@{
    Name      = 'Patrick Hand (PatrickHand-Regular.ttf)'
    Module    = 'the application resources (handwriting font)'
    Version   = ''
    License   = 'OFL-1.1'
    Copyright = "Copyright (c) 2010-2012 Patrick Wagesreiter (mail@patrickwagesreiter.at)`nhttps://fonts.google.com/specimen/Patrick+Hand"
}
$list = @($components.Values | Sort-Object Name) + $libcxx + $font

# --- 2. The licences that are involved ------------------------------------------------------------------------------
function Get-LicenseIds([string]$Expression) {
    $Expression -split '[\s()]+' | Where-Object { $_ -and $_ -notin @('AND', 'OR', 'WITH', 'NOASSERTION', 'NONE') }
}

function Get-LicenseText([string]$Id) {
    $own = Join-Path $repository "LICENSES\$Id.txt"
    if ($Id -eq 'OFL-1.1' -and (Test-Path $own)) { return (Get-Content $own -Raw -Encoding UTF8).Trim() }
    if ($extractedTexts.ContainsKey($Id)) { return $extractedTexts[$Id].Trim() }
    $cached = Join-Path $CacheDir "$Id.txt"
    if (-not (Test-Path $cached)) {
        Write-Host "  downloading the text of $Id"
        Invoke-WebRequest -UseBasicParsing -Uri ($spdxTextUrl -f $Id) -OutFile $cached
    }
    (Get-Content $cached -Raw -Encoding UTF8).Trim()
}

$ids = $list | ForEach-Object { Get-LicenseIds $_.License } | Sort-Object -Unique
$texts = [ordered]@{}
foreach ($id in $ids) { $texts[$id] = Get-LicenseText $id }

# --- 3. The document ------------------------------------------------------------------------------------------------
$line = '=' * 78
$out = New-Object System.Text.StringBuilder
function Add([string]$Text = '') { [void]$out.Append($Text.Replace("`r`n", "`n")).Append("`n") }

Add "THIRD-PARTY NOTICES - Pivnicek 2.0"
Add $line
Add "This application is built with Qt $QtVersion, which is used under the GNU LGPL version 3 (see the licence texts"
Add "of the LGPL and the GPL, shown in the About screen). Qt contains the third-party components below, and the"
Add "application package contains the LLVM C++ runtime and the handwriting font Patrick Hand (SIL Open Font License"
Add "1.1; the font is not part of Qt). Their notices and licences are reproduced here."
Add ""
Add "The components are those listed in The Qt Company's SBOM files for the Qt modules used by the application"
Add "(qtbase, qtdeclarative, qtsvg); not every component is necessarily present in every Qt build. Where a"
Add "component is offered under several licences (for example 'FTL OR GPL-2.0-only' for FreeType), the application"
Add "uses the permissive one (the FreeType Licence)."
Add ""
Add "Generated by tools/generate-notices.ps1 from the Qt SBOM files of Qt $QtVersion."
Add ""
Add "PART 1 - COMPONENTS ($($list.Count))"
Add $line
foreach ($c in $list) {
    Add ""
    Add (("* $($c.Name) $($c.Version)").TrimEnd())
    Add "  Part of: $($c.Module)"
    Add "  Licence: $($c.License)"
    if ($c.Copyright -and $c.Copyright -ne 'NOASSERTION') {
        foreach ($copyrightLine in ($c.Copyright -split "`n")) { Add "  $($copyrightLine.Trim())" }
    }
}
Add ""
Add ""
Add "PART 2 - LICENCE TEXTS ($($texts.Count))"
Add $line
foreach ($id in $texts.Keys) {
    Add ""
    Add "--- $id ---"
    Add ""
    Add $texts[$id]
}

[System.IO.File]::WriteAllText($Output, $out.ToString(), (New-Object System.Text.UTF8Encoding($false)))
Write-Host "Written $Output : $($list.Count) components, $($texts.Count) licence texts, $([int]((Get-Item $Output).Length / 1KB)) KB" -ForegroundColor Green
