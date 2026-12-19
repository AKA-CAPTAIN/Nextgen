// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#pragma once

#include <QString>
#include <QStringList>

/// Snapshots an instance before a risky operation (pack upgrade/downgrade)
/// so it can be restored with one call if something goes wrong.
namespace PackRollback {

/// Copies the mods, configs, pack metadata and instance settings into
/// <instanceRoot>/backups/<timestamp>-<reason>/ and returns that folder.
/// An empty string means the snapshot failed.
QString createSnapshot(const QString& instanceRoot, const QString& reason);

/// Snapshot folders, newest first.
QStringList listSnapshots(const QString& instanceRoot);

/// Puts a snapshot back. Returns the number of restored files, or -1.
int restoreSnapshot(const QString& instanceRoot, const QString& snapshotDir);

}  // namespace PackRollback
