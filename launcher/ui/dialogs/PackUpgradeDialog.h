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

#include <QDialog>
#include <QPair>
#include <QString>
#include <QVector>

#include "modplatform/PackUpgradeApply.h"
#include "modplatform/PackUpgradePlanner.h"

class BaseInstance;
class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;
class PackUpgradeResolverTask;

/// Plans and applies a modpack upgrade or downgrade to another Minecraft
/// version and loader. A snapshot is taken before anything changes and the
/// previous state can be restored afterwards.
class PackUpgradeDialog : public QDialog {
    Q_OBJECT

   public:
    explicit PackUpgradeDialog(BaseInstance* instance, QWidget* parent = nullptr);

   private slots:
    void buildPlan();
    void resolverFinished();
    void applyPlan();
    void restorePreviousState();

   private:
    void populateMinecraftVersions();
    void fillTable();
    void promptForMissingMods();
    void updateApplyButton();
    void setBusy(bool busy);

    BaseInstance* m_instance;
    QComboBox* m_versionCombo;
    QComboBox* m_loaderCombo;
    QTableWidget* m_table;
    QLabel* m_status;
    QPushButton* m_planButton;
    QPushButton* m_applyButton;
    QPushButton* m_restoreButton;

    QVector<PackPlanItem> m_plan;
    PackUpgradeApply::MissingPolicy m_missingPolicy = PackUpgradeApply::MissingPolicy::DisableOld;
    bool m_missingResolved = false;
    bool m_busy = false;
    PackUpgradeResolverTask* m_resolver = nullptr;

    QString m_snapshotDir;
    QVector<QPair<QString, QString>> m_previousComponents;
};
