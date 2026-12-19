// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackUpgradePlanner.h"

#include <QMap>

namespace PackUpgradePlanner {

QVector<PackPlanItem> buildPlan(const QVector<PackModEntry>& mods, const PackTarget& target, const ModVersionResolver& resolver)
{
    QVector<PackPlanItem> plan;
    plan.reserve(mods.size());
    for (const auto& mod : mods) {
        PackPlanItem item;
        item.mod = mod;
        PackResolvedVersion resolved;
        if (!resolver || !resolver(mod, target, resolved) || resolved.version.isEmpty()) {
            item.action = PackPlanItem::Action::Missing;
        } else if (resolved.version == mod.version || (!resolved.hash.isEmpty() && !mod.hash.isEmpty() && resolved.hash == mod.hash)) {
            item.action = PackPlanItem::Action::Keep;
        } else {
            item.action = PackPlanItem::Action::Change;
            item.newVersion = resolved.version;
            item.newFile = resolved.file.isEmpty() ? mod.file : resolved.file;
            item.downloadUrl = resolved.downloadUrl;
            item.hash = resolved.hash;
            item.hashType = resolved.hashType;
        }
        plan.append(item);
    }
    return plan;
}

QMap<QString, int> summarize(const QVector<PackPlanItem>& plan)
{
    QMap<QString, int> counts;
    for (const auto& item : plan) {
        const QString key = item.action == PackPlanItem::Action::Keep      ? "keep"
                            : item.action == PackPlanItem::Action::Change  ? "change"
                            : item.action == PackPlanItem::Action::Disable ? "disable"
                                                                           : "missing";
        counts[key] += 1;
    }
    return counts;
}

}  // namespace PackUpgradePlanner
