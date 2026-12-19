# Nextgen

A fork of [Prism Launcher](https://prismlauncher.org) 12.0.0, focused on comfort,
safety and power-user tooling. GPL-3.0, like its parent.

## What Nextgen adds

- **Theme gallery and editor** - ten built-in themes plus a theme that follows
  your desktop palette, a live editor, and import/export.
- **Instance health** - a checker that finds duplicate mods, known conflicts,
  wrong Java, low memory, Minecraft version mismatches and crash causes, with
  one-click, undoable fixes.
- **Pack surgeon** - upgrade or downgrade a modpack to another Minecraft version:
  it resolves each mod on Modrinth, shows what changes and what is missing, and
  takes a rollback snapshot first.
- **Performance mods** - an opt-in panel that installs verified performance mods
  (Sodium, Lithium, FerriteCore...) for the instance's loader and version.
- **Offline accounts with skins and capes** - local skin/cape files per offline
  profile, with an optional CustomSkinLoader integration.
- **External games** - run any native game binary as an instance, with a ready
  preset for [Horizon](https://playhorizon.dev) (Minecraft rewritten in Rust).
- **Reproducible exports** - a lockfile of the exact mods and hashes, plus
  anonymized log export for sharing.
- **CLI** - `nextgen --check <instance>`, `nextgen --launch <instance>`,
  `nextgen --export <instance>`.
- **Iraqi Arabic translation** - `ar_IQ`, shown as "العربية (العراقية)".

## Build

Arch Linux example:

```bash
sudo pacman -S --needed base-devel git cmake ninja pkgconf \
  qt6-base qt6-tools qt6-svg qt6-wayland qt6-5compat \
  extra-cmake-modules cmark libarchive qrencode tomlplusplus zlib \
  gamemode openjdk17

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build
```

Run it with `./build/nextgen`.

## Language files

Translations live in `launcher/translations/local/` and are compiled into the
binary. To improve the Iraqi Arabic text, edit
`launcher/translations/local/ar_IQ.po` and rebuild - untranslated strings fall
back to English.

## License

GPL-3.0-or-later. Nextgen is a fork of Prism Launcher, which is a fork of
MultiMC. All upstream copyright notices are kept.
