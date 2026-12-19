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
#include <QVector>

#include "modplatform/PerfModInjection.h"

class BaseInstance;
class QLabel;
class QPushButton;
class QTableWidget;

/// Lets the user review and install a curated set of verified performance mods
/// matching the instance's loader and Minecraft version, or remove the ones
/// this feature previously injected.
class PerfModDialog : public QDialog {
    Q_OBJECT

   public:
    PerfModDialog(BaseInstance* instance, QWidget* parent = nullptr);

   private:
    void startLookup();
    void fillTable();
    void installSelected();
    void removeInjected();
    void updateButtons();

    BaseInstance* m_instance;
    QString m_loader;
    QString m_minecraft;
    QVector<PerfModDef> m_candidates;
    QVector<PerfModVersion> m_resolved;
    QTableWidget* m_table;
    QLabel* m_status;
    QPushButton* m_refreshButton;
    QPushButton* m_installButton;
    QPushButton* m_removeButton;
    QPushButton* m_closeButton;
    bool m_busy = false;
};
