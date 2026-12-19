# Prism Nextgen - engineering brief

You are a senior C++/Qt engineer acting as an AI coding agent.
This document is your complete task brief. Read all of it before changing anything.
It is written to work with any capable model - no model-specific tricks.

## 0. Where you work

- Project root: `/home/zulfiqar/Projects/PrismLauncher-12.0.0`
- You run inside Morphy **directly on the user's Linux machine**, with real file,
  shell, build and test access - exactly like a terminal coding agent. You are not
  in a browser sandbox: edit the files in place, run the build and tests yourself,
  and never ask the user to copy code out of a chat or download generated files.
- Work **directly inside that directory only**. Do not open, edit or clean anything
  outside it (no home-directory tweaks, no system settings, no other projects).
- It is a fork of Prism Launcher 12.0.0. The product we are building is called **Nextgen**.
- If you need a decision that is not specified here, stop and ask. Do not invent product behavior.

## 1. Mission

Make the most comfortable, safest and most powerful Minecraft launcher for power users,
while staying merge-friendly with upstream Prism Launcher.

## 2. Ground rules

- License GPL-3.0-or-later. Keep upstream copyright headers, add ours.
- Never ship Prism's name or logo in the UI. "Nextgen" everywhere.
  The README may say "fork of Prism Launcher".
- Prefer new files and small hooks over rewrites, so future upstream merges stay possible.
- No piracy and no license bypass. Offline accounts are a local convenience feature
  (Prism already supports them). Skins/capes are local cosmetics.
- No telemetry of our own. No ads.
- Every feature must degrade gracefully when a network API fails.
- Never store secrets in plain text outside the keyring Prism already uses.

## 3. Environment and build

Arch Linux reference setup:

```
sudo pacman -S --needed base-devel git cmake ninja pkgconf \
  qt6-base qt6-tools qt6-svg qt6-wayland qt6-5compat \
  extra-cmake-modules cmark libarchive qrencode tomlplusplus zlib \
  gamemode openjdk17
```

Build and test:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

A Minecraft account is optional during development; offline instances are enough
for most UI work.

## 4. Performance goals (launcher, game, and Rust client)

These are first-class requirements, not afterthoughts. Measure before/after and put the
numbers in the PR description.

**Launcher**
- Cold start to usable window: target under 2 seconds on a 4-core laptop.
- Lazy-load icons/screenshots/news; no blocking network calls during startup.
- Memory: keep the launcher under ~300 MB with 50 instances.
- Downloads: bounded concurrency, resume support, hash verification.
- UI: no freezes over 100 ms; long work always in tasks with progress.

**Game (Java instances)**
- JVM presets per game version and RAM size (G1GC tuned defaults; Aikar flags for servers).
- Detect wrong Java version and offer the right runtime.
- Optional performance-mod injection (see F8).

**Horizon (Minecraft rewritten in Rust)**
- Integration must not add overhead: launch it as a native external process,
  stream its stdout/stderr into the console, no Java involved.
- Provide a preset that finds `horizon-launcher` on PATH or in the usual install dirs.

## 5. Feature backlog (each with acceptance criteria)

### Phase 1 - foundation

**F1. Rebranding (`Nextgen`)**
- Window title, About dialog, application id `org.nextgen.launcher`, desktop file,
  icons, translation strings.
- Accept: nothing in the UI says "Prism" except the attribution page.

**F2. Theme gallery and editor**
- 9+ built-in themes (light, dark, 7 accent variants).
- Import the current system palette (Qt palette and KDE `kdeglobals`).
- Editor: colors, font, corner radius, density, live preview.
- Export/import theme files.
- Accept: instant switching, persists across restart, every screen themed.

**F3. Instance health panel**
- Per instance warnings with one-click fixes: wrong version, missing dependency,
  duplicate mods, low memory, old loader, wrong Java, accidentally disabled mods.
- Every fix is undoable.
- Accept: checks have tests and each fix action is demonstrated.

**F4. Launcher performance pass**
- Implement the launcher performance goals of section 4, with before/after numbers.

### Phase 2 - the pack surgeon

**F5. Modpack upgrade / downgrade**
- Right-click an instance -> "Upgrade/Downgrade to version...".
- Resolve every mod against the target Minecraft version and loader via Modrinth
  and CurseForge, honoring user overrides.
- Confirmation dialog: changed, unchanged, disabled, and **missing** mods. For missing
  ones ask: continue without them, keep the old version disabled, or cancel.
- Automatic rollback snapshot `instance.backup-<timestamp>` before anything.
- Accept: after the operation the pack launches, or the rollback restores the old state.

**F6. AutoFix for mod conflicts**
- Detect duplicate mod ids, the same mod in several files, known incompatible pairs
  (Sodium vs Embeddium, OptiFine vs anything, duplicate Mixin libraries, client-only
  mods on a server instance, Fabric and Forge mixed).
- Parse the latest crash report and map common signatures to a cause.
- Ranked fixes, explained in one sentence, applied one by one with undo.
- Accept: a crafted broken instance (duplicate Sodium + OptiFine) is repaired and launches.

**F7. Crash analyzer**
- On a non-zero exit, read `crash-reports/` and `latest.log`, explain the cause in
  plain language, name the suspect mod, and offer: disable it, open the log,
  copy an anonymized report.

**F8. Performance injection**
- Per-instance panel "Recommended performance mods" (Sodium, Lithium, FerriteCore,
  ImmediatelyFast, Entity Culling...) filtered by loader and version, pinned,
  hash verified.
- Opt-in, review list, and "remove all injected" in one click.
- Accept: injection on a Fabric 1.21 instance installs valid mods and the game starts.

### Phase 3 - accounts, skins, external games

**F9. Offline accounts++**
- Multiple offline profiles, custom name, stable UUID (UUIDv3 of the name, the scheme
  vanilla offline servers use).
- Per-profile skin and cape files with a 3D preview.
- Optional in-game application via CustomSkinLoader or a local skin server
  (authlib-injector) - explicit user choice, never silent.
- Accept: preview shows the skin; with the mod path enabled it appears in game.

**F10. Skin/cape viewer**
- 3D body, rotate/zoom, HD skins (64x64 and legacy 64x32), slim/classic arms,
  cape and elytra preview, PNG import/export.

**F11. External game instances (Horizon / Minecraft Rust)**
- New instance type "External game": executable, arguments with placeholders
  (`{instanceDir}`, `{mcDir}`), working directory, environment, icon.
- stdout/stderr captured into the normal console tab.
- Horizon preset: detect `horizon-launcher`, add a "play" button.
- Accept: launching from the instance list works and the log appears in Console.

### Phase 4 - convenience and hardening

**F12. Full instance copy ("copy and play")**
- Extend the copy dialog with: saves, servers, options.txt (FOV, keybinds, everything),
  resource packs, shaders, mod configs, screenshots, and a "settings only" mode.

**F13. Reproducible export/import**
- Lockfile export (mod names, versions, hashes, loader, Java) and import to recreate
  the exact instance.
- Anonymized log export (strip username, UUID, tokens, IPs, paths).

**F14. CLI**
- `nextgen launch --instance <id> [--server host] [--offline]`
- `nextgen export --instance <id> --out file.zip`
- `nextgen check --instance <id>`

**F15. Arabic / RTL polish**
- Every page readable in RTL, translated strings, no clipped layouts.

**F16. Security audit**
- Review: zip extraction on pack import (zip-slip), path traversal in instance ids,
  shell command construction for Java, symlink handling, download hash verification,
  parsing of untrusted pack files.
- Fix findings, add regression tests, and keep a private disclosure to upstream.

## 6. Quality fixes to make along the way

- Replace hardcoded colors with theme values (needed for F2).
- Guard all file paths that come from zips or remote metadata.
- Use `qWarning` categories consistently instead of `printf`.
- Remove dead code you touch; do not reformat unrelated files.
- Keep translations up to date (`lupdate`/`lrelease` flow of the repo).


## 6.5 Clean code that reads like a human wrote it

This is a hard requirement. Reviewers must not be able to tell the code was
generated. Concretely:

- **Follow the existing style.** The repo has a `.clang-format` (indent 4,
  column limit 140). Run `clang-format` on every file you touch and match the
  naming conventions of the surrounding code (`m_` members, `QString`/`QWidget*`
  style parameters, `auto*` where Prism uses it).
- **Comments explain why, never what.** No comment restating the next line.
  No section banners, no "TODO: implement this", no placeholder prose.
- **No AI tells:** no emojis anywhere, no "generated by" notes, no over-abstracted
  helper-of-a-helper, no defensive checks for situations that cannot happen,
  no giant doc comments on obvious getters.
- **Small and focused:** one feature per commit, message like
  `ui: add theme editor preview`. Do not reformat or "clean up" untouched files.
- **Real tests, written like a person would:** cover the edge cases that matter
  (bad input, missing files, network failure), not thirty versions of the happy path.
- **Self-review the diff before finishing:** remove debug prints, dead code,
  unused includes, and leftovers. If something is unfinished, say so explicitly
  instead of hiding it behind a comment.
- If a piece of code could plausibly be mistaken for machine output, rewrite it
  until it reads like a careful contributor's work.

## 7. Non-goals

- No DRM/account bypass, no "crack" features.
- No ads, no telemetry of our own.
- No rewrite of the launcher in another language.

## 8. Engineering protocol

- Small commits, message style `area: what changed`.
- Every feature: code + unit tests + manual test notes (logs/screenshots) in the PR text.
- `ctest` must stay green.
- Wrap external APIs behind our own small abstraction.
- Update `README-nextgen.md` and the CHANGELOG for user-visible changes.
- Stop and ask when a product decision is missing; list options with pros and cons.

## 9. Definition of done

The feature is merged with tests, documentation is updated, the launcher builds from a
clean checkout, and the acceptance criteria are demonstrated. Nothing outside
`/home/zulfiqar/Projects/PrismLauncher-12.0.0` was touched.

## 10. Suggested order of work

1. F1, F2, F4 (identity + themes + speed)
2. F3, F6, F7 (health, conflicts, crashes)
3. F5, F8 (pack upgrade, performance mods)
4. F9, F10, F11 (accounts, skins, Horizon)
5. F12, F13, F14, F15
6. F16 security audit, then polish

Report progress after each feature with: what changed, test results, and performance numbers.
