# Pivníček 2.0 – release (MD files/MILESTONES.md milestone 36)

Copyright (c) 2026 Prokop Bocek. All rights reserved. This file was created by Prokop Bocek.

The release is the Android `arm64-v8a` package of the version in `CMakeLists.txt` (`project(Pivnicek VERSION …)`; the version code is
`QT_ANDROID_VERSION_CODE` there and **must grow with every package that is uploaded or installed over an earlier one**).

## 1. Making the signed package

1. **The release keystore** is made once and lives **outside** the repository (`build.ps1` refuses a keystore under the repository; `*.jks` and
   `*.keystore` are also in `.gitignore`). Keep at least two copies of it and of its password in different places: a package signed with another key
   cannot update the installed application, and Google Play ties the application to the key.

   ```
   & 'C:\Program Files\Android\Android Studio\jbr\bin\keytool.exe' -genkeypair -keystore D:\keys\pivnicek-release.jks -alias pivnicek `
       -keyalg RSA -keysize 4096 -validity 10000
   ```

2. **Build, sign and audit** (the passwords are asked for; `QT_ANDROID_KEYSTORE_STORE_PASS` / `QT_ANDROID_KEYSTORE_KEY_PASS` can be set instead and are
   never put on a command line):

   ```
   .\build.ps1 -Configuration Release -Toolset android_arm64_v8a -Aab -KeystorePath D:\keys\pivnicek-release.jks -KeyAlias pivnicek -CheckLicenses
   ```

   Result in `bin\Release-android_arm64_v8a\`: `android-build-release-signed.apk` (side-loading) and `android-build-release.aab` (Google Play). A signed
   build does not copy the unsigned APK next to them. Without `-KeystorePath` the result is **unsigned** (`…-unsigned.apk` cannot be installed on a phone).
   Never distribute a Debug package (`-CheckLicenses` fails on it on purpose).
3. **Check the signature** of the result: `apksigner verify --verbose --print-certs bin\Release-android_arm64_v8a\android-build-release-signed.apk`
   (the certificate must be the release key, not `Android Debug`), and `adb shell dumpsys package cz.prokopbocek.pivnicek2 | findstr versionName`
   after the installation.
4. **Licence gate** (MD files/LICENSING.md 2.5.2): `-CheckLicenses` above must end with *Licence audit passed*. On a machine where `aapt2` prints nothing the
   audit now **fails** instead of passing (it used to report "(none)" permissions); then check the permissions by hand:
   `aapt2 dump permissions <apk>` must show only `android.permission.POST_NOTIFICATIONS` and `….DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION`
   (the application's own, signature-level permission added by an Android toolkit library), and `aapt2 dump xmltree --file AndroidManifest.xml <apk>` must
   show `allowBackup=false`.
5. **The Qt source archive** is stored with the release artifacts (the link of the About screen must keep working; LGPL, MD files/LICENSING.md 2.5.1 rule 5):
   `https://download.qt.io/official_releases/qt/6.12/6.12.0/single/qt-everywhere-src-6.12.0.tar.xz` (about 423 MiB). The addresses of the About screen
   (the archive, `…/6.12.0/submodules/`, `https://www.qt.io/download-open-source`) answered with HTTP 200 on 2026-11-19. Keep the archive next to the
   package, for example `releases\2.0.0\qt-everywhere-src-6.12.0.tar.xz`, with its checksum from `…/single/md5sums.txt`.

## 2. Privacy statement

Google Play requires a **public address of the privacy statement** for an application that handles personal data (here: the age, weight and height of the
guest). The text below is the statement; it has to be published on a page of the author's choice and a **contact address** added (the freeware terms,
question Q18, deliberately have none – that is the author's decision).

### Česky

**Zásady ochrany soukromí – Pivníček 2.0**

Aplikace Pivníček 2.0 ukládá vše, co do ní zadáte (jméno hosta, jeho pohlaví, věk, výšku a váhu, účty, počty piv a jejich ceny, místa, jídelní lístek a
nastavení), **pouze v paměti vašeho telefonu**. Aplikace nepoužívá internet (nemá k němu oprávnění), nic nikam neodesílá, neobsahuje reklamy, analytiku
ani cizí služby a data nezálohuje do účtu Google. Autor aplikace k vašim údajům nemá přístup.

Jediné oprávnění, které aplikace žádá, je zobrazování oznámení. Používá se výhradně pro připomínky zmeškaného piva v pivním účtu; zobrazují se, jen dokud
aplikace běží, a lze je vypnout v nastavení.

Údaje o věku, váze, výšce a pohlaví se používají jen k hrubému výpočtu koncentrace alkoholu a času vystřízlivění. Je to odhad, ne měření, a není to
tvrzení, že je bezpečné řídit.

Všechny údaje smažete odinstalováním aplikace (nebo v nastavení systému Android: Aplikace → Pivníček 2.0 → Úložiště → Vymazat data). Kontakt: *(doplnit)*.

### English

**Privacy statement – Pivníček 2.0**

Pivníček 2.0 stores everything you enter (the guest's name, gender, age, height and weight, the checks, the beer counts and prices, the locations, the menu
and the settings) **only in the storage of your phone**. The application does not use the internet (it has no permission for it), sends nothing anywhere,
contains no advertising, analytics or third-party services, and does not back the data up to a Google account. The author of the application has no
access to your data.

The only permission the application asks for is showing notifications. It is used only for the reminders of a missed beer in the beer check; they are shown
only while the application is running and can be switched off in the settings.

The age, weight, height and gender are used only for a rough calculation of the alcohol concentration and of the sober time. It is an estimate, not a
measurement, and not a statement that it is safe to drive.

You delete all the data by uninstalling the application (or in the Android settings: Apps → Pivníček 2.0 → Storage → Clear data). Contact: *(to be added)*.

## 3. Google Play *Data safety* form (answers)

| Question | Answer |
|----------|--------|
| Does the application collect or share any of the required user data types? | **No** – the data never leaves the device (no network permission, no SDK that sends data). Google's definition of "collect" is the transmission of data off the device. |
| Is all of the user data encrypted in transit? | Not applicable (nothing is transmitted). |
| Can the user request that data is deleted? | Not applicable (nothing is collected); the user deletes the data by uninstalling or by clearing the application's storage in the Android settings. |
| Privacy policy | the public address of the statement of section 2 |
| Advertising ID, ads, in-app purchases, account | none |
| Permissions declared | `POST_NOTIFICATIONS` only (declare its purpose: reminders of a missed beer, switchable) |
| Content rating | alcohol is the subject: answer the questionnaire honestly (the application only counts drinks; it does not sell or promote alcohol); the target audience is **adults only** (18+), not children |
| Backup | disabled in the manifest (`allowBackup=false`) – consistent with "stays on the device" |

## 4. Store listing

**Name:** Pivníček 2.0 (30 characters allowed)

### Česky

*Krátký popis (80 znaků):* Počítadlo piv a účtů do hospody – zapisujte piva jedním tahem prstu.

*Dlouhý popis:*

Pivníček 2.0 je jednoduché počítadlo piv a pivních účtů do hospody a na oslavu.

• **Pivní účet** – zapisujte piva tahem prstu po displeji, jako čárky na pivním tácku. Aplikace počítá celkovou cenu a průměrnou dobu mezi pivy a
v animovaném půllitru ukazuje, kolik z něj zbývá.
• **Běžný účet** – přidávejte položky z jídelního lístku (pivo, jídlo, drinky) s cenou, objemem a obsahem alkoholu.
• **Hosté a místa** – pamatuje si hosta (věk, váhu, výšku, pohlaví), místa a historii sezení.
• **Odhad alkoholu** – hrubý odhad koncentrace alkoholu a času vystřízlivění podle hosta, vlastního prahu střízlivosti a vypitého množství.
• **Připomínky** – volitelně vás upozorní, že už dlouho nepadlo pivo (jen dokud aplikace běží).
• Světlý i tmavý vzhled, česky i anglicky, na výšku i na šířku.
• **Soukromí** – vše zůstává jen ve vašem telefonu. Žádný internet, žádné reklamy, žádný účet.

**Odhad alkoholu je hrubý výpočet, ne měření. Není to tvrzení, že je bezpečné řídit. Aplikace je určena dospělým.**

### English

*Short description (80 characters):* A pub tab and beer counter – count your beers with a swipe of a finger.

*Full description:*

Pivníček 2.0 is a simple beer counter and bar tab for the pub and for a party.

• **Beer check** – count the beers by swiping across the screen, like tally marks on a beer mat. The application shows the total price and the average
time between the beers, and an animated mug shows how much of it is left.
• **Standard check** – add items of the menu (beer, food, drinks) with their price, volume and alcohol content.
• **Guests and locations** – remembers the guest (age, weight, height, gender), the places and the history of the sessions.
• **Alcohol estimate** – a rough estimate of the alcohol concentration and of the time until you are sober, from the guest, your own sobriety threshold
and the amount drunk.
• **Reminders** – optionally tells you that no beer has been counted for a long time (only while the application is running).
• Light and dark theme, Czech and English, portrait and landscape.
• **Privacy** – everything stays on your phone. No internet, no advertising, no account.

**The alcohol estimate is a rough calculation, not a measurement. It is not a statement that it is safe to drive. For adults only.**

### Graphics still to be made by the author

The launcher icon exists (`android/res`); the store also needs a 512 × 512 icon, a 1024 × 500 feature graphic and at least two phone screenshots
(take them in both languages from the signed package on the real phone, section 5).

## 5. Test on a real arm64 phone (the acceptance of milestone 36)

Nothing in this list was tried by the author of the build scripts – there is no arm64 phone attached to the development machine (only an x86_64
emulator). Fill in the result column (PASS / FAIL, the phone, the Android version).

| # | What | Result |
|---|------|--------|
| 1 | Clean install of `android-build-release-signed.apk` (`adb install` or by copying the file); the application starts, the loading screen, the main menu | |
| 2 | The certificate is the release key (`apksigner verify --print-certs`); the About screen shows the right version (`2.0.0`), the Qt links open | |
| 3 | Upgrade install over an earlier package (once an earlier release exists: the same keystore, a **higher version code**, `adb install -r`): the database survives, nothing is lost (the procedure and the checks are in `ACCEPTANCE.MD`, *Upgrade test*) | |
| 4 | Data persistence: a beer check with beers, a price, a standard check, the guest; force-stop the application, start it again | |
| 5 | **The feel of the beer check gesture** (the 2 cm marks, a multi-touch swipe, no accidental counts when scrolling or touching the total) and **the haptic tick** | |
| 6 | The animated glass and sun at the real frame rate (also at 83+ beers); the foam melts at 3/4, 1/2 and an empty mug | |
| 7 | The total in the handwriting font: legible at the real size, two lines under it, a long number (*3527,5*) fits | |
| 8 | **Back does not fold the application** (gesture and three-button navigation): on every screen it goes one step back; on the main menu it closes the application as the platform does and does not leave a dead screen | |
| 9 | Reminders of a missed beer: (a) the application minimized, the phone asleep for longer than the interval (Doze) – the notification appears; (b) the application **swiped away from the recent apps** – **no** notification; (c) with the *Notifications* switch off – no notification; (d) the permission dialog on Android 13+, also when it is refused | |
| 10 | The two lines of the sober time, the sobriety threshold of the guest, the history, the locations screen with a long list and the "+" strip always visible (milestones 35a, 35b) | |
| 11 | The category toolbar of the menu screen and of the item picker (35b) | |
| 12 | Czech and English, light and dark theme, landscape, the font scale of the system (see the known limits in `ACCEPTANCE.MD`) | |
| 13 | TalkBack: the radio buttons, the *Notifications* switch, the sober time, the history, the total, the glass | |
| 14 | No unneeded permission in *App info → Permissions* (only Notifications); the application does not appear in the network usage | |
| 15 | The remaining *not tried … real phone (milestone 36)* rows of `ACCEPTANCE.MD` | |

## 6. Final check before the upload

- [ ] The copyright notices (`COPYRIGHT`, the headers of the files, the About screen) and `LICENSES/THIRD_PARTY_NOTICES.txt` are current; `tst_licensing`,
      `tst_aboutinfo` and `tst_translations` pass (`.\build.ps1 -Toolset mingw_64 -Test`).
- [ ] Czech and English texts proof-read once more (`src/translations/pivnicek_{cs,en}.ts`, no `unfinished`).
- [ ] The version in `CMakeLists.txt` and the version code are the intended ones.
- [ ] The signed package passes sections 1.3, 1.4 and 5; the Qt source archive is stored next to it (1.5).
- [ ] The privacy statement is published and its address and the contact are filled in (2, 3).
