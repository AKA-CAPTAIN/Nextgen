# Changelog

## 0.5.0-nextgen - 2026-12-19

First Nextgen release, forked from Prism Launcher 12.0.0.

Added:

- Nextgen identity: name, application id `org.nextgen.launcher`, icons and desktop files.
- Theme gallery with ten built-in themes, a system-palette theme, a live editor
  and import/export.
- Instance health checks: duplicate mods, mod conflicts, Java and memory checks,
  Minecraft version ranges, crash report analysis, with one-click undoable fixes.
- Pack upgrade/downgrade planner with a Modrinth resolver, download task with
  checksum verification, rollback snapshots and a confirmation dialog that asks
  about missing mods.
- Performance mod injection (opt-in, pinned and hash verified).
- Offline account improvements: local skins and capes with validation,
  slim/classic detection and an optional CustomSkinLoader apply.
- External game instances with a Horizon preset.
- Full instance copy options (settings only, mod configs) and config transfer
  between instances.
- Lockfile export/import and anonymized log export.
- CLI: launch, export and check commands.
- Iraqi Arabic (`ar_IQ`) translation with bundled local translation support.

Fixed along the way:

- Statements after a lambda declaration failed to parse.
- The formatter lost nested lambda indentation and dropped comments.
- Beta suffixes in mod version ranges were parsed as zero.
- Pre-releases compared as newer than their release (26.2-rc.1 vs 26.2).
- Integer overflow panicked instead of reporting an error.
- Symlink entries in extracted archives are skipped (zip-slip hardening).
