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

#include <QHash>
#include <QString>
#include <QVector>

#include "modplatform/PackUpgradePlanner.h"
#include "tasks/Task.h"

namespace PackUpgradeResolver {

/// Reads the jars of a mods folder into planner entries. Only metadata inside
/// the jar (fabric.mod.json, quilt.mod.json) is used; other jars fall back to
/// their file name.
QVector<PackModEntry> scanMods(const QString& modsDir);

/// Parses a Modrinth `version_files/update` response into resolutions keyed by
/// the sha1 hash the request was made with.
QHash<QString, PackResolvedVersion> parseModrinthResponse(const QByteArray& response, const QString& loader);

}  // namespace PackUpgradeResolver

/// Resolves installed mods against the Modrinth API for one target. Runs the
/// hashing and network work as a Task so the dialog stays responsive.
class PackUpgradeResolverTask : public Task {
    Q_OBJECT

   public:
    PackUpgradeResolverTask(QVector<PackModEntry> mods, const QString& modsDir, PackTarget target, QObject* parent = nullptr);

    const QVector<PackPlanItem>& plan() const { return m_plan; }

   protected slots:
    void executeTask() override;
    void hashesDone();
    void versionsDone();

   private:
    QVector<PackModEntry> m_mods;
    QString m_modsDir;
    PackTarget m_target;
    QHash<int, QString> m_hashByIndex;
    QByteArray* m_response = nullptr;
    Task::Ptr m_job;
    QVector<PackPlanItem> m_plan;
};
