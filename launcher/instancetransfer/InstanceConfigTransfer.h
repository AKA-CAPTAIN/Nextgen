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

/// What to move from one instance's game folder to another.
struct ConfigTransferOptions {
    bool gameOptions = true;     // options.txt, optionsof.txt, optionsshaders.txt
    bool modConfigs = true;      // config/, defaultconfigs/, kubejs/config/
    bool servers = true;         // servers.dat, servers.dat_old
    bool resourcePacks = false;  // resourcepacks/
    bool shaderPacks = false;    // shaderpacks/
    bool screenshots = false;    // screenshots/
    bool mods = false;           // mods/ (the mod files themselves)
    bool overwrite = true;       // replace files that already exist in the target
};

struct TransferPlan {
    QStringList toCopy;     // relative paths
    QStringList conflicts;  // relative paths present in both sides
};

namespace InstanceConfigTransfer {

/// Lists what would be copied (no changes on disk).
TransferPlan plan(const QString& sourceGameDir, const QString& targetGameDir, const ConfigTransferOptions& options);

/// Copies according to the options. Files overwritten in the target are first
/// saved under backupDir (when given). Returns the copied relative paths.
QStringList execute(const QString& sourceGameDir, const QString& targetGameDir, const ConfigTransferOptions& options,
                    const QString& backupDir);

}  // namespace InstanceConfigTransfer
