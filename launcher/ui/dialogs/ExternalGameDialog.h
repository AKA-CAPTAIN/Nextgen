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

class QComboBox;
class QLineEdit;
class QPlainTextEdit;

/// Creates a new external game instance (optionally from the Horizon preset).
class ExternalGameDialog : public QDialog {
    Q_OBJECT

   public:
    explicit ExternalGameDialog(const QString& instancesRoot, QWidget* parent = nullptr);

    QString instanceDir() const { return m_instanceDir; }

   private:
    void applyPreset(int index);
    void browseExecutable();
    void accept() override;

    QString m_instancesRoot;
    QString m_horizonPath;
    QString m_instanceDir;
    QComboBox* m_preset;
    QLineEdit* m_name;
    QLineEdit* m_executable;
    QLineEdit* m_arguments;
    QLineEdit* m_workDir;
    QLineEdit* m_gameDir;
    QPlainTextEdit* m_environment;
};
