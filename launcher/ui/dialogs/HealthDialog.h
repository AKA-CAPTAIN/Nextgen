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

class BaseInstance;
class QLabel;
class QScrollArea;
class QVBoxLayout;

/// Shows the findings of InstanceHealth for one instance, with one-click
/// (undoable) fixes for the mod files it can safely disable.
class HealthDialog : public QDialog {
    Q_OBJECT

   public:
    HealthDialog(BaseInstance* instance, QWidget* parent = nullptr);

   private:
    void refresh();
    void openSettings(const QString& tab);

    BaseInstance* m_instance;
    QVBoxLayout* m_findingsLayout;
    QLabel* m_summary;
};
