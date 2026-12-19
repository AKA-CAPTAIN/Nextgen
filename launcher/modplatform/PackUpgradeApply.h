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
#include <QVector>
#include <functional>

#include "modplatform/PackUpgradePlanner.h"

/// Applies a pack plan to an instance's mods folder after taking a rollback
/// snapshot. Any failure restores the snapshot and undoes partial work.
namespace PackUpgradeApply {

/// What to do with a mod the resolver could not match for the target.
enum class MissingPolicy {
    DisableOld,  // keep the old file disabled
    RemoveOld,   // drop the old file (still in the snapshot)
};

struct Result {
    bool ok = false;
    bool rolledBack = false;
    int changed = 0;
    int disabled = 0;
    int removed = 0;
    QString snapshotDir;
    QString error;
};

/// Puts the new file for a Change item at `destination` (a temporary path in
/// the mods folder). Return false and set `error` when it cannot be fetched.
using FileFetcher = std::function<bool(const PackPlanItem& item, const QString& destination, QString& error)>;

Result apply(const QString& instanceRoot,
             const QString& modsDir,
             const QVector<PackPlanItem>& plan,
             MissingPolicy missingPolicy,
             const FileFetcher& fetcher);

}  // namespace PackUpgradeApply
