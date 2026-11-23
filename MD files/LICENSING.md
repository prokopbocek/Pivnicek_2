<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Licensing: the free (open-source) licence of Qt

> Moved out of `SPEC.MD` (section 2.5). The numbering 2.5.x is kept because code, scripts and documents refer to it; other section numbers (3.x) refer to `SPEC.MD`.

The application is **freeware** and uses Qt under the free **GNU LGPL version 3** (the installed Qt is the
open-source edition: `C:\Qt\licenseInfo.txt` says `License type [Opensource]`). This brings obligations, which this
section turns into rules. *(This is an engineering checklist, not legal advice.)*

## 2.5.1 Rules

1. **Only Qt modules that are available under the LGPLv3 may be used.** Modules that Qt offers only under the
   GPL (or commercially) must **not** be linked, imported from QML, deployed in the package, or added later.
   The licence of a module is the `SPDX-License-Identifier` in its headers (`C:\Qt\6.12.0\<kit>\include\<Module>`):
   `… OR LGPL-3.0-only …` is allowed; `LicenseRef-Qt-Commercial OR GPL-3.0-only` is **not**.
   Checked on the installed Qt 6.12.0:
   - **Allowed** (and used): Core, Gui, Network, OpenGL, Qml (+ QmlMeta, QmlModels, QmlWorkerScript, QmlIntegration),
     Quick (+ QuickLayouts, QuickShapes, QuickEffects, QuickTemplates2, QuickControls2 with its styles), Sql, Svg;
     build and test tools: LinguistTools, Test.
   - **Forbidden (GPL-only in this installation):** Qt Charts (+ ChartsQml), the whole **Qt Quick 3D** family
     (Quick3D, Quick3DUtils, Quick3DRuntimeRender, Quick3DParticles, Quick3DXr, Quick3DHelpers, Quick3DAssetUtils,
     Quick3DAssetImport, Quick3DIblBaker, Quick3DGlslParser), **Qt Quick Timeline**, **Qt Network Auth**, and the
     Qt Designer / QML tooling libraries. Any other add-on must be checked before it is used.
2. **Qt is linked dynamically** (the default on Android: `libQt6*.so` inside the package). Never link Qt statically,
   and do not modify Qt. (If Qt is ever modified, the modifications must be published under the LGPL.)
3. **Release packages must not contain the QML tooling (debugging) plugins.** `androiddeployqt` bundles Qt's
   `qmltooling` plugins by default, even in a Release build, and one of them (`qmldbg_quick3dprofiler`) pulls in
   `libQt6Quick3DUtils`, which is **GPL-3.0-only**. The remedy:
   `qt_import_plugins(pivnicek EXCLUDE_BY_TYPE qmltooling)` for every configuration except Debug removes all of
   them. **Debug packages (which still contain them) must never be distributed.**
4. **The About screen (3.6) shows** the application name, version and copyright; the freeware terms of the
   application; **"Built with Qt"** with the Qt version and the addresses from which Qt can be downloaded
   (source code included); that Qt is used under the LGPLv3; the **complete text of the LGPLv3 and of the GPLv3**
   (the LGPL is an additional permission on top of the GPL and refers to it); and the notices of the third-party
   code inside Qt and of the C++ runtime.
5. **Source code of Qt:** because unmodified Qt is used, a link to Qt's official source archive is sufficient:
   `https://download.qt.io/official_releases/qt/6.12/6.12.0/single/qt-everywhere-src-6.12.0.tar.xz`
   (and the module archives under `…/6.12.0/submodules/`); general download page `https://www.qt.io/download-open-source`
   The addresses are checked again at every release, and the
   source archive of the exact version should be kept with the release artifacts in case the link disappears.
6. **The freeware terms of the application must not forbid what the LGPL grants:** replacing the Qt libraries
   with a modified version of the same Qt, and reverse engineering to the extent needed to debug such
   modifications. The terms apply to the application's own code only.
7. **Third-party notices.** Qt contains third-party code (for example FreeType, HarfBuzz, libpng, libjpeg,
   PCRE2, zlib, SQLite) and the package contains the LLVM C++ runtime (`libc++_shared.so`). Their licence notices
   are collected into `LICENSES/THIRD_PARTY_NOTICES.txt` and shown in the About screen. The list is generated from
   the SPDX / SBOM files that Qt installs for the used modules (`C:\Qt\6.12.0\android_arm64_v8a\sbom\qtbase-6.12.0.spdx.json`,
   `qtdeclarative-…`, `qtsvg-…`) and from Qt's documentation page *Android GNU C++ Run-time Licensing*
   (`C:\Qt\Docs\Qt-6.12.0\qtdoc\android-runtime-licensing-notes.html`). The handwriting font of the beer check total
   (3.17) is third-party code as well: only a font under the SIL Open Font License 1.1 (or another licence that allows bundling it in an
   application) may be used; its licence text is in `LICENSES/` and its notice in `THIRD_PARTY_NOTICES.txt` and the About screen.
8. **Trademarks:** "Qt" is named only factually ("Built with Qt"). The Qt logo is not used unless Qt's brand
   guidelines are followed, and nothing suggests that The Qt Company endorses the application.
9. **The Qt version is pinned** (6.12.0). Changing it re-opens this checklist: licences of modules can differ
   between versions.

## 2.5.2 Verification (automated where possible)

- **Module allow-list test:** a unit test (`tst_licensing`) reads the `find_package(Qt6 … COMPONENTS …)` lists of
  all `CMakeLists.txt` files and fails when a component is not on the allow-list of rule 1.
- **Package audit:** `.\Build_scripts\build.ps1 -CheckLicenses` opens the built `.apk` / `.aab` and
  fails when it contains a `libQt6*.so` that is not on the allow-list, or any `Quick3D` / `qmldbg` file.
  The audit is run on Release packages; it is also run once on a Debug package to show that it detects the
  problem (negative test).
- **Texts:** a unit test checks that the licence texts and notices bundled into the application are not empty and
  that the LGPLv3 text starts with the expected title.

## 2.5.3 Further requirements

1. **No GPL-only library in the package** (`libQt6Quick3DUtils` came in through the QML tooling plugins; rule 3). This is the one real violation risk.
2. **Debug builds must not be shipped** (they contain the tooling plugins and a QML debug server).
3. **The package asks for no permission the application does not need:** `INTERNET`, `ACCESS_NETWORK_STATE` and
   `WRITE_EXTERNAL_STORAGE` (added by Qt's Android deployment because Qt Network is linked) are removed
   (`tools:node="remove"` in the manifest); this is also needed for an honest privacy statement. The only permission the
   application adds is `POST_NOTIFICATIONS` (3.16).
4. **Personal data.** The application stores guest name, age, gender, weight and height. They stay on the phone (no network), but
   the privacy statement / Google Play *Data safety* form must say so, and the About screen mentions it.
5. **Licence texts** are bundled in full (LGPL-3.0 and GPL-3.0), and the repository has a `LICENSES/`
   folder (own freeware terms, LGPL-3.0, GPL-3.0, OFL-1.1, third-party notices). The own files keep the "created by
   Prokop Bocek" header (2.2); `COPYRIGHT` points to `LICENSES/`.
6. **The freeware terms** are the text of 3.6 (Q18); no contact address.
7. **If the author later wants a closed-source or statically linked build, or a GPL-only Qt module**, a commercial
   Qt licence is required; the rules above are what the free licence permits.
8. **`libc++_shared.so`** (LLVM) is bundled: its notice is part of the third-party notices (rule 7).
9. **The AndroidManifest template** in `android/` is derived from Qt's template; the comment at
   its top says so. Whether Qt's template files carry a licence of their own is to be checked in the Qt sources.
