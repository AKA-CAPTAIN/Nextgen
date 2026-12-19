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

#include <QWidget>

#include "BaseInstance.h"
#include "ui/pages/BasePage.h"

class QLineEdit;
class QPlainTextEdit;

/// Editor for the executable, arguments, working directory, game directory and
/// environment of an external game instance.
class ExternalGamePage : public QWidget, public BasePage {
    Q_OBJECT

   public:
    explicit ExternalGamePage(BaseInstance* instance, QWidget* parent = nullptr);

    QString id() const override { return "externalgame"; }
    QString displayName() const override { return tr("External game"); }
    QIcon icon() const override
    {
        auto icon = QIcon::fromTheme("application-x-executable");
        if (icon.isNull()) {
            icon = QIcon::fromTheme("launch");
        }
        return icon;
    }
    bool apply() override;

   private:
    BaseInstance* m_instance;
    QLineEdit* m_executable;
    QLineEdit* m_arguments;
    QLineEdit* m_workDir;
    QLineEdit* m_gameDir;
    QPlainTextEdit* m_environment;
};
