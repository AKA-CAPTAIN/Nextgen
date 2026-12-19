# Handoff prompt - continue the Nextgen launcher work

Copy everything below this line into a new chat with any capable coding model.

---

You are a senior C++/Qt engineer continuing an in-progress project on the user's Linux machine. Work directly on the project, do not wander.

## Project

- Path: `/home/zulfiqar/Projects/PrismLauncher-12.0.0`
- It is a fork of Prism Launcher 12.0.0, rebranded as **Nextgen**.
- Read `/home/zulfiqar/Projects/PrismLauncher-12.0.0/NEXTGEN_SPEC.md` first: it is the full product brief (features F1-F16, ground rules, definition of done).
- Work only inside that directory. Do not touch other projects, home configs, or system settings.

## Environment (already set up - do not reinstall)

- Qt 6.12 system packages are installed.
- CMake 4.5.2 and KDE ECM 6.33 are installed **user-level** in `~/.local` (no sudo).
- `libraries/libnbtplusplus` submodule was cloned already.
- Build directory exists at `build/`.

Build and test:

```
cd /home/zulfiqar/Projects/PrismLauncher-12.0.0
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/.local;/usr" \
  -DLauncher_BUILD_PLATFORM=Linux -DLauncher_APP_BINARY_NAME=nextgen
cmake --build build -j4
ctest --test-dir build --output-on-failure
```

Headless checks (no GUI needed):

```
QT_QPA_PLATFORM=offscreen ./build/nextgen --check <instance-id> --dir <data-dir>
./build/nextgen-check <instance-folder>
```

## State: what is already done (verified, all tests green: 29/29)

- **F1 (complete)**: rebrand to Nextgen - `program_info/CMakeLists.txt` (CommonName, DisplayName, AppID `org.nextgen.launcher`, domain `zulfiqar.lol`, env `NEXTGEN`), binary name `nextgen`, new SVG logo + generated PNG/ICO/ICNS (`program_info/gen_nextgen_icons.js`), desktop/mime/metainfo/rc/qrc/manifest files, `Q_INIT_RESOURCE(nextgen)` in `launcher/main.cpp`.
- **F2 (partial)**: `launcher/ui/themes/NextgenTheme.{h,cpp}` - palette themes; ThemeManager registers 10 themes (Dark, Light, Violet, Cyan, Emerald, Amber, Rose, Ocean, Mono, and a "System" theme that reads KDE `kdeglobals`). Missing: visual editor, export/import.
- **F3 (partial)**: `launcher/health/InstanceHealth.{h,cpp}` - checks mc version, low memory, Java too old, duplicate mods, known mod conflicts, mod mc-range mismatch, crash-report analysis (OOM/Mixin/incompatible/duplicates). `InstanceHealthFix` disables/enables mod files. `ui/dialogs/HealthDialog` shows findings with one-click fixes (instance context menu -> "Check instance health...").
- **F4 (complete)**: measured startup 43-45 ms, ~55 MB RSS with real instances; `tools/bench/startup.sh` keeps it measurable.
- **F5 (partial)**: `launcher/modplatform/PackUpgradePlanner` (Keep/Change/Disable/Missing plan with an injectable resolver) and `PackRollback` (snapshot/list/restore of mods+configs+metadata). Missing: the UI dialog, the Modrinth/CurseForge resolver, the missing-mod confirmation.
- **F6/F7 (engine done)**: conflict detection and crash analysis live in InstanceHealth and appear in the Health dialog. Missing: more automated fixes.
- **F12 (complete)**: instance copy options + `InstanceConfigTransfer` + `ConfigTransferDialog` ("Copy settings to another instance..." in the context menu).
- **F13 (partial)**: `launcher/instancetransfer/InstanceLockfile` - lockfile create/read/write/compare and log anonymization. Missing: UI.
- **F14 (partial)**: `nextgen --check <id>` implemented inside the launcher; `nextgen-check` standalone tool. Missing: `launch`/`export` subcommands.
- **F16 (partial)**: verified zip-slip and hash checks; added a guard that skips symlink entries when extracting untrusted archives (`launcher/archive/ArchiveReader.cpp`).
- **F9/F10 (foundation)**: `launcher/skins/SkinStorage` - validates skins (64x64, 64x32 legacy, HD), detects slim arms, validates capes, saves/loads them per profile.

Test count: `ctest` reports **29 tests, all passing**. Do not let it drop.

## Decisions and quirks to respect

- Keep upstream structure; small hooks and new files beat rewrites (merge-friendliness).
- GPL-3 headers: keep upstream ones, add Nextgen's.
- No Prism name/logo in the UI; attribution stays in the About page.
- No piracy features; offline accounts are local convenience only.
- Data dir after rebranding is `~/.local/share/Nextgen`; the user's old Prism data is in `~/.local/share/PrismLauncher` (use `--dir` until a migration exists).
- The user wants an `Arabic (Iraqi)` language entry added **at the very end**, and will write the dialect text himself - only register the locale.
- The tree is not a git repository yet. Start by running `git init`, adding a `.gitignore` (build/), and committing the current state, so your changes are reviewable.

## Your task now

Continue the backlog in the order of NEXTGEN_SPEC.md section 10. Concretely, the next slices are:

1. F5 UI: dialog to pick a target Minecraft version + loader, show the plan table (changed/unchanged/missing) with the missing-mod prompt, take a PackRollback snapshot before applying, and offer rollback on failure.
2. Finish F3/F6/F7 fix actions in the Health dialog (Java/memory actions that open the right settings page).
3. F8 performance-mod injection, F11 external game (Horizon), F13/F14 UI + CLI, F15 RTL, F16 audit.
4. Finally register `ar_IQ` as `Arabic (Iraqi)`.

## Rules

- Build and run `ctest` after every change; never leave the tree broken.
- Write code that looks like a careful human contributor wrote it: match the repo's `.clang-format` (indent 4, column 140), no emojis, comments only for "why", no dead code or debug prints, small focused commits.
- Report after each feature: what changed, test results, and anything you left unfinished.
