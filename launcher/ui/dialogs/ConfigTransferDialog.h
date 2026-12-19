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
#include <QList>

#include "instancetransfer/InstanceConfigTransfer.h"

class BaseInstance;
class QCheckBox;
class QComboBox;
class QLabel;

/// Copies in-game settings and mod configs from one instance to another.
class ConfigTransferDialog : public QDialog {
    Q_OBJECT

   public:
    ConfigTransferDialog(BaseInstance* source, const QList<BaseInstance*>& targets, QWidget* parent = nullptr);

   private slots:
    void performTransfer();

   private:
    ConfigTransferOptions chosenOptions() const;
    BaseInstance* selectedTarget() const;

    BaseInstance* m_source;
    QList<BaseInstance*> m_targets;
    QComboBox* m_targetCombo;
    QLabel* m_summaryLabel;
    QCheckBox* m_gameOptions;
    QCheckBox* m_modConfigs;
    QCheckBox* m_servers;
    QCheckBox* m_resourcePacks;
    QCheckBox* m_shaderPacks;
    QCheckBox* m_screenshots;
    QCheckBox* m_mods;
    QCheckBox* m_overwrite;
};
