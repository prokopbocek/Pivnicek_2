<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Milestones

The overview of all milestones and the description of what is still open. The finished milestones are described in
`MD files/MILESTONES_ARCHIVE.md` (history, not read in everyday work); the current behaviour of the application is in `SPEC.MD`.

Every milestone ends in a working, committed state and follows these rules:

- new files carry the copyright notice (SPEC 2.2); new UI text exists in Czech and English (SPEC 2.1, guarded by `tst_translations`);
- unit tests for the logic and a check on the emulator; both ABIs build; all tests of earlier milestones keep passing;
- the licence rules of SPEC 2.5 hold;
- schema changes are new migrations, never edits of old ones (SPEC 3.10), each tested with a fixture database of the previous version.

When a milestone is finished: mark it `[x] done` below, move its description with its *Implementation Notes* to
`MILESTONES_ARCHIVE.md` and keep only the table row here.

## Overview

| # | Milestone | Status |
|---|-----------|--------|
| 0 | Environment and "Hello Pivníček" | [x] done |
| 1 | Project skeleton, localization and conventions | [x] done |
| 2 | Data layer (SQLite) and models | [x] done |
| 3 | Main screen (check) UI | [x] done |
| 4 | Menu configuration screen | [x] done |
| 5 | Adding items to the check | [x] done |
| 6 | Removing items and clearing the check | [x] done |
| 7 | Localization completion and review | [x] done |
| 8 | Polish | [x] done |
| 9 | Licence compliance groundwork | [x] done |
| 10 | Terminology and the changed behaviour of the check screen | [x] done |
| 11 | Pre-configured menu | [x] done |
| 12 | Main menu and settings screen | [x] done |
| 13 | About screen | [x] done |
| 14 | Data model: guests, sessions, checks | [x] done |
| 15 | Session life cycle on the check screen | [x] done |
| 16 | Guest dialog | [x] done |
| 17 | Sessions screen (closed sessions) | [x] done |
| 18 | Beer check | [x] done |
| 19 | Phase 2 polish and verification | [x] done |
| 20 | *(moved: it is the last milestone, 36)* | – |
| 21 | Empty sessions, item order, haptic feedback of the drawn beer | [x] done |
| 22 | Selection mode and *Clear all* in the Sessions screen | [x] done |
| 23 | Locations | [x] done |
| 24 | Choosing the location when a session starts | [x] done |
| 25 | Guest dialog: pre-filled, new fields, new ranges | [x] done |
| 26 | Beer records, beer history, average beer consumption time | [x] done |
| 27 | Beer check entry area and the animated glass | [x] done |
| 28 | Alcohol concentration and sober time estimate | [x] done |
| 29 | Reminders of a missed beer | [x] done |
| 29a | Polish from the author's test | [x] done |
| 30 | Phase 3 polish and verification | [x] done |
| 31 | Alcohol metering | [x] done |
| 32 | Back button, notifications switch, reminders only while the application runs | [x] done |
| 33 | Beer check display: clouds of the sun, sober time estimate, beer history | [x] done |
| 34 | Standard check entry starts at 1; total price of the beer check | [x] done |
| 35 | Phase 3 follow-up polish and verification | [x] done |
| 35a | Phase 3 UI tweaks | [x] done |
| 35b | Sobriety threshold and category toolbar | [x] done |
| 36 | Release for real phones (arm64-v8a) | [ ] open |

## Open milestone

### Milestone 36 – Release for real phones (arm64-v8a)

The last milestone: the publication of the application. The release contains the whole functional specification (`SPEC.MD`, section 3).

- `Android arm64-v8a` Release build signed with a release keystore stored **outside** the repository; APK for
  side-loading and AAB for Google Play (optionally multi-ABI).
- **Licence gate:** `.\Build_scripts\build.ps1 -CheckLicenses` on the final package (SPEC 2.5.2) – no GPL-only library, no unneeded
  permission (the only one added by the application is `POST_NOTIFICATIONS`); the About screen shows the right
  version; `LICENSES/` is complete (including the licence of the handwriting font); the Qt source link works; the Qt 6.12.0 source
  archive is stored with the release artifacts.
- **Privacy statement** / Google Play *Data safety* text (guest data, including age, weight and height, stays on the device; the
  notification permission is used only for the reminders of a missed beer, which can be switched off in the settings and work only while the
  application runs) and the store listing texts in Czech and English; the listing says that the alcohol estimate is not a measurement.
- Test on a real arm64 device: clean install, upgrade install from the previous release (the database must
  survive), data persistence, the feel of the beer check gesture, haptic feedback, the animated glass and sun, the total in the handwriting font,
  **Back does not fold the application**, and the reminders of a missed beer: with the application minimized and the phone asleep for a longer time, **not
  after the application was swiped away from the recent apps**, and not with the switch off.
- Final check of the copyright notices and of the translations.

**Acceptance:** the signed `arm64-v8a` package installs and runs on a physical phone and the whole functional
specification (`SPEC.MD`, section 3) is verified on it.

*Status: prepared, **not finished** – the signed package and the real-phone test need the author (no release keystore exists and no arm64 phone was available; the
only attached device is the x86_64 emulator). The milestone stays open until the checklist of `Docs/RELEASE.MD` section 5 is filled in on a phone.*

*Implementation Notes (so far):*
- **Files:** `Build_scripts/build.ps1` (`-KeystorePath` / `-KeyAlias`: signs the APK and AAB through Qt's `QT_ANDROID_SIGN_APK/AAB`, the passwords from `QT_ANDROID_KEYSTORE_*_PASS` or asked for, a keystore inside the repository is refused, the unsigned APK is not copied to `bin/` next to a signed one), `tools/check-apk-libraries.ps1` (the audit fails when `aapt2` prints no manifest data; it used to report "(none)" permissions and pass), `android/AndroidManifest.xml` (`android:allowBackup="false"`: without it Android copied the database, with the guest's age, weight and height, to the user's Google account, against "stored only on this phone"), new `Docs/RELEASE.MD` (signing procedure, privacy statement and *Data safety* answers, Czech and English store listing, real-phone checklist, final checklist).
- **`CMakeLists.txt`:** unchanged (version 2.0.0, version code 1); no new `QML_ELEMENT` types.
- **Verified:** a Release `arm64-v8a` APK and AAB built (`bin/Release-android_arm64_v8a`, unsigned): the library audit passed (64 libraries, no Quick3D / `qmldbg`), the permissions are `POST_NOTIFICATIONS` and the library's own `DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`, `allowBackup=false`, version `2.0.0` / code 1; the signing path worked with a throwaway keystore (deleted; the result carried a v3 signature); desktop tests 20/20; the three Qt source addresses of the About screen answered HTTP 200 (the archive is 423 MiB).
- **Left for the author:** make the release keystore and sign (`Docs/RELEASE.MD` 1), store the Qt 6.12.0 source archive with the release, publish the privacy statement with a contact address, make the store graphics, run `Docs/RELEASE.MD` section 5 on a real arm64 phone (including the upgrade install, which needs an earlier release with a lower version code).

## Future tasks

No further milestone is planned. A new requirement of the author becomes a new milestone here (below 36 in the table, or before it when it has to be
released with it); its source document goes to `Docs/` and its merged behaviour to `SPEC.MD`.
