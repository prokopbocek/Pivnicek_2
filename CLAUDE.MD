# Project Rules: Pivníèek 2.0 (Qt 6.12.0 C++ & QML for Android)

## Source of Truth & Exploration (Code-First)
- **Codebase is the primary source of truth.** Always inspect the relevant C++ and QML files first to understand current behavior and architecture.
- **Documentation is reference-only:** Do **NOT** read `SPEC.MD`, `MD files/DECISIONS_RESOLVED.md`, `MD files/DATABASE.md`, or `MD files/LICENSING.md` upfront. Search or read specific sections only when verifying an ambiguous business rule, DB schema migration, or Qt licensing constraint.
- **Ignore archives:** Never read `MD files/MILESTONES.md` or `MD files/MILESTONES_ARCHIVE.md` unless explicitly asked to work on a numbered milestone.

## Architecture & Directory Structure
- `src/Entities/` — Immutable domain classes (`Check`, `Item`, `Entry`, `Options`, `Session`, `Guest`, `Location`, `Category`) with encapsulated state.
- `src/Repositories/` — Data access via `IRepository<T>`, `RepositoryNotifier`, and `Repositories::instance()` (handles SQLite persistence and `Repositories::transaction()`).
- `src/Services/` — Stateless business logic (`CheckCalculationService`, `AlcoholCalculationService`, `BeerCheckRulesService`, etc.). No DB access, no UI dependencies.
- `src/` (models & controllers) — `QAbstractListModel` implementations and QML facades (`SessionController`, `CheckEditor`, `GuestEditor`, etc.). Read via repositories, mutate via copy + `repository.update(copy)`, calculate via services.
- `src/qml/` — Declarative UI (`EntryDisplay.qml` is the unified entry list component).

### Hard Architectural Rules
- **Strict layer separation:** Never put SQL/DB calls in models or QML. Never put business formulas or rules in repositories, models, or QML.
- **Schema migrations:** Never edit existing DB migrations; schema changes must be new migrations tested against a fixture of the previous version.
- **Copyright & translations:** Every new source file must carry the copyright notice. User-facing UI strings in QML are written in Czech (`qsTr("...")`) and must also exist in English translations (`tst_translations` enforces this).

## Build, Testing & Debugging
- **Build system:** CMake + Ninja (C++20).
- **Desktop build & unit tests:**
  - Compile: `cmake --build tmp/Debug-mingw_64 --parallel 2>&1 | grep -i -E "error:|warning:|failed"`
  - Run tests: `QT_QPA_PLATFORM=offscreen ctest --test-dir tmp/Debug-mingw_64 --output-on-failure --timeout 15`
  - **Never pipe `ctest` into `tail`**, and always keep `--timeout 15` so hanging tests fail fast.
- **Android build:** `.\Build_scripts\build.ps1` (both ABIs must build cleanly; use `-CheckLicenses` when touching dependencies/permissions).
- **QML static analysis:** Run `qmllint` after modifying `.qml` files.
- **Device logs:** `adb logcat -d -s Qt:V *:F | tail -n 50` (always use `-d` and `tail`).
- **Bash output rule:** Filter verbose build logs; never print full Ninja or Gradle success output.

## Context & Credit Optimization
- **Ignore generated files:** Never read or search inside `build/`, `tmp/`, `.gradle/`, `.qtcreator/`, or generated files (`moc_*.cpp`, `qrc_*.cpp`, `*.qmltypes`).
- **Use subagents for exploration:** Delegate searches spanning more than 3 files to a subagent (`Task` / `Explore`).
- **Targeted edits:** Read large files with `offset`/`limit` or `Grep`, and prefer `Edit` over full-file `Write`.

## Qt 6.12 C++ & QML Conventions
- **Type registration:** Use `QML_ELEMENT` / `QML_SINGLETON` in headers with `qt_add_qml_module` in `CMakeLists.txt`. Never use `qmlRegisterType` or `setContextProperty`.
- **Strict QML (`qmlsc` / `qmlcachegen` compatible):**
  - Start every `.qml` file with `pragma ComponentBehavior: Bound`.
  - Declare explicit property types (avoid untyped `property var`).
  - Reference parent properties via explicit `id`, never unqualified.
- **Android UI:** Use `QCoreApplication::requestPermission()` for runtime permissions; respect safe areas, DPI scaling, and `Flickable` / `ListView` rules.
- **Code language:** All identifiers, comments, commits, and logs must be in English.
- **Class Design & Encapsulation:**
  - Use `class` instead of `struct` for any type with invariants, methods, or more than 3 fields. Reserve `struct` strictly for trivial, passive POD/DTO aggregates.
  - Enforce strict access control (`public` interface first, followed by `protected` and `private` members). Keep all member variables `private` with explicit getters/setters or immutable constructors.
  - **No excessive inlining:** Keep header files (`.h`) clean with declarations only. Place method implementations in `.cpp` files (except trivial single-line getters or template code).

