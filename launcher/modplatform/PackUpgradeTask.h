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

#include <QTemporaryDir>

#include "modplatform/PackUpgradeApply.h"
#include "tasks/Task.h"

/// Downloads the changed mods of a plan and then applies it. The instance is
/// only touched once every download has arrived, so a network failure never
/// needs a rollback.
class PackUpgradeTask : public Task {
    Q_OBJECT

   public:
    PackUpgradeTask(const QString& instanceRoot,
                    const QString& modsDir,
                    QVector<PackPlanItem> plan,
                    PackUpgradeApply::MissingPolicy missingPolicy,
                    QObject* parent = nullptr);

    const PackUpgradeApply::Result& result() const { return m_result; }

   protected slots:
    void executeTask() override;

   private:
    struct Download {
        int planIndex = 0;
        QString tempPath;
    };

    void startNextDownload();
    void finishApply();

    QString m_instanceRoot;
    QString m_modsDir;
    QVector<PackPlanItem> m_plan;
    PackUpgradeApply::MissingPolicy m_missingPolicy;
    QVector<Download> m_downloads;
    int m_downloadIndex = 0;
    QTemporaryDir m_tempDir;
    Task::Ptr m_job;
    PackUpgradeApply::Result m_result;
};
