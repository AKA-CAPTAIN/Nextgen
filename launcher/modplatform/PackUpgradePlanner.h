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

#include <functional>
#include <QString>
#include <QVector>

/// One mod of a modpack, as far as the planner needs to know it.
struct PackModEntry {
    QString modId;
    QString name;
    QString version;
    QString file;
};

struct PackTarget {
    QString minecraft;
    QString loader;
};

/// What will happen to one mod when the pack moves to another version.
struct PackPlanItem {
    enum class Action { Keep, Change, Disable, Missing };

    Action action = Action::Keep;
    PackModEntry mod;
    QString newVersion;  // filled for Change
    QString newFile;     // filled for Change
};

/// Resolves a mod to a version for the target, or an empty string if none
/// exists. This is the seam where Modrinth/CurseForge searches plug in.
using ModVersionResolver = std::function<bool(const PackModEntry& mod, const PackTarget& target, QString& version, QString& file)>;

namespace PackUpgradePlanner {

/// Builds the plan for moving `mods` to `target`. Every mod ends up as
/// Keep (same version available), Change (another version), Disable (the
/// user chose to keep the old one disabled) or Missing (nothing found).
QVector<PackPlanItem> buildPlan(const QVector<PackModEntry>& mods, const PackTarget& target,
                                const ModVersionResolver& resolver);

/// Counts the plan by action, for the confirmation dialog.
QMap<QString, int> summarize(const QVector<PackPlanItem>& plan);

}  // namespace PackUpgradePlanner
