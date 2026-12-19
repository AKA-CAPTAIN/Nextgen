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
class QTableWidget;

/// Shows the instance's reproducible lockfile and lets the user export it or
/// compare an exported lockfile with the current instance contents.
class LockfileDialog : public QDialog {
    Q_OBJECT

   public:
    explicit LockfileDialog(BaseInstance* instance, QWidget* parent = nullptr);

   private:
    void exportLockfile();
    void importLockfile();
    void fill();

    BaseInstance* m_instance;
    QLabel* m_summary;
    QTableWidget* m_table;
};
