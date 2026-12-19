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

#include <QMap>
#include <QString>
#include <QVector>
#include <functional>

/// One mod of a modpack, as far as the planner needs to know it.
struct PackModEntry {
    QString modId;
    QString name;
    QString version;
    QString file;
    QString hash;  // sha1 of the installed file, when known
};

struct PackTarget {
    QString minecraft;
    QString loader;
};

/// A version a resolver found for the target. An empty version means nothing
/// suitable exists.
struct PackResolvedVersion {
    QString version;
    QString file;  // empty keeps the current file name
    QString downloadUrl;
    QString hash;
    QString hashType;
};

/// What will happen to one mod when the pack moves to another version.
struct PackPlanItem {
    enum class Action { Keep, Change, Disable, Missing };

    Action action = Action::Keep;
    PackModEntry mod;
    QString newVersion;  // filled for Change
    QString newFile;     // filled for Change
    QString downloadUrl;
    QString hash;
    QString hashType;
};

/// Resolves a mod to a version for the target, or returns false if none exists.
/// This is the seam where Modrinth/CurseForge lookups plug in.
using ModVersionResolver = std::function<bool(const PackModEntry& mod, const PackTarget& target, PackResolvedVersion& resolved)>;

namespace PackUpgradePlanner {

/// Builds the plan for moving `mods` to `target`. Every mod ends up as
/// Keep (same version available), Change (another version), Disable (the
/// user chose to keep the old one disabled) or Missing (nothing found).
QVector<PackPlanItem> buildPlan(const QVector<PackModEntry>& mods, const PackTarget& target, const ModVersionResolver& resolver);

/// Counts the plan by action, for the confirmation dialog.
QMap<QString, int> summarize(const QVector<PackPlanItem>& plan);

}  // namespace PackUpgradePlanner
