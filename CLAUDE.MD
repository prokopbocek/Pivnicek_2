# Project Rules: Qt 6.12.0 (Pure C++ & QML for Android)

## Build, QML Linting & Debugging
- Build system: CMake + Ninja (C++20, target platform: Android).
- Compile: `cmake --build build --parallel 2>&1 | grep -i -E "error:|warning:|failed"`
- QML static analysis: `qmllint` (run after modifying `.qml` files, if available in PATH).
- Device logs: `adb logcat -d -s Qt:V *:F | tail -n 50` (always limit output with `tail`; never run a continuous `adb logcat` stream without `-d`).
- **Bash output rule:** Always filter build and log outputs. Never print verbose success logs from Ninja or Gradle.

## Milestone Workflow (SPEC.md)
- When working from `SPEC.md`, implement **only one specified milestone per session**. Do not proceed to the next milestone without explicit instruction.
- Before finishing a milestone:
  1. Verify successful compilation and a clean `qmllint` pass.
  2. Mark the completed milestone as `[x]` in `SPEC.md`.
  3. Add an *Implementation Notes:* sub-list under the completed milestone (max 4 bullets: modified files, `CMakeLists.txt` updates, and new `QML_ELEMENT` types).

## Context & Credit Optimization Rules
- **Ignore generated files:** Never read or search inside `build/`, `.gradle/`, `.qtcreator/`, or generated files (`moc_*.cpp`, `qrc_*.cpp`, `*.qmltypes`).
- **Use subagents for exploration:** Delegate codebase mapping or searches spanning more than 3 files to a subagent (`Task` / `Explore`) to keep the main context clean.
- **Targeted file reading:** For large C++ and QML files, read only relevant sections (`offset` and `limit`) or search with `Grep`.
- **No full-file rewrites:** Always prefer targeted modifications (`Edit`) over overwriting entire files (`Write`).

## Architecture & Coding Style (Qt 6.12 C++ & QML)
- **Strict C++/QML separation:** Keep all business logic, networking, file I/O, and data models (`QAbstractListModel`) in C++. Use QML strictly for declarative UI and minimal UI states.
- **Modern type registration:** Always use `QML_ELEMENT` (or `QML_SINGLETON`) in C++ headers combined with `qt_add_qml_module` in `CMakeLists.txt`. Never use deprecated `qmlRegisterType` or `setContextProperty`.
- **Strict QML (qmlsc / qmlcachegen compatible):**
  - Add `pragma ComponentBehavior: Bound` at the top of every `.qml` file.
  - Always declare explicit property types (e.g., `required property string title`, `property int count: 0`; avoid untyped `property var`).
  - Avoid unqualified access to parent properties (always reference via explicit `id`).
- **Android specifics in C++:** Use `QCoreApplication::requestPermission()` for runtime permissions. Design UI for mobile screens (safe area margins, DPI scaling, `Flickable` / `ListView` for scrollable content).
- **Language rules:** Write all code, identifiers, comments, and logs in English. Write user-facing UI strings in QML in Czech, wrapped in `qsTr("...")`.
