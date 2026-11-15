# Pravidla projektu: Qt 6.12.0 (Èisté C++ & QML pro Android)

## Build, kontrola QML a ladìní
- Build systém: CMake + Ninja (C++20, cílová platforma Android).
- Kompilace: `cmake --build build --parallel 2>&1 | grep -i -E "error:|warning:|failed"`
- Kontrola QML syntaxe a typù: `qmllint` (spouštìj po úpravách `.qml` souborù, pokud je v PATH).
- Ètení logù ze zaøízení: `adb logcat -d -s Qt:V *:F | tail -n 50` (vdy omez poèet øádkù pøes `tail`, nikdy nespouštìj nekoneènı stream `adb logcat` bez `-d`).
- **Pravidlo pro Bash:** Vdy filtruj vıstupy kompilace a logù. Nikdy nevypisuj úspìšné logy z Ninji nebo Gradle.

## Workflow s milestony (SPEC.md)
- Pøi práci podle `SPEC.md` implementuj **vdy pouze jeden zadanı milestone**. Nepokraèuj na další bez vıslovného pokynu.
- Pøed ukonèením práce na milestonu:
  1. Ovìø kompilaci a èistı prùchod pøes `qmllint`.
  2. V `SPEC.md` oznaè dokonèenı milestone jako `[x]`.
  3. Pod dokonèenı milestone pøipiš sekci *Poznámky z realizace:* (max 4 odráky: upravené soubory, zmìny v `CMakeLists.txt` a nové `QML_ELEMENT` typy).

## Pravidla pro úsporu kontextu a kreditù
- **Ignoruj vygenerované soubory:** Nikdy neèti ani neprohledávej sloky `build/`, `.gradle/`, `.qtcreator/` ani vygenerované soubory (`moc_*.cpp`, `qrc_*.cpp`, `*.qmltypes`).
- **Subagenti pro prùzkum:** Pro mapování vazeb mezi C++ modely/controllery a QML nebo hledání napøíè více ne 3 soubory vdy deleguj prùzkum na subagenta (`Task` / `Explore`).
- **Cílené ètení:** U vìtších C++ a QML souborù èti pouze relevantní úseky (`offset` a `limit`) nebo vyhledávej pomocí `Grep`.
- **Zákaz pøepisování celıch souborù:** Vdy pouívej cílené úpravy (`Edit`) místo kompletního pøepisu (`Write`).

## Architektura a styl kódu (Qt 6.12 C++ & QML)
- **Èisté oddìlení C++ a QML:** Veškerá byznys logika, síová komunikace, práce se soubory a datové modely (`QAbstractListModel`) patøí vıhradnì do C++. V QML piš pouze deklarativní UI a minimální UI stavy.
- **Moderní registrace typù:** Vdy pouívej makro `QML_ELEMENT` (pøípadnì `QML_SINGLETON`) v C++ hlavièkách a registraci pøes `qt_add_qml_module` v `CMakeLists.txt`. Nikdy nepouívej zastaralé `qmlRegisterType` ani `setContextProperty`.
- **Kvalitní QML (kompatibilní s qmlsc/qmlcachegen):**
  - Na zaèátek kadého `.qml` souboru pøidávej `pragma ComponentBehavior: Bound`.
  - Vdy uvádìj explicitní typy vlastností (napø. `required property string title`, `property int count: 0`, nikdy netypované `property var`, pokud to není nutné).
  - Nepouívej ne kvalifikovanı pøístup k vlastnostem rodièù (vdy odkazuj pøes explicitní `id`).
- **Android specifika v C++:** Pro systémová oprávnìní pouívej vıhradnì `QCoreApplication::requestPermission()`. Respektuj mobilní UI (bezpeèné okraje displeje, škálování DPI, `Flickable` / `ListView` pro posuvnı obsah).
