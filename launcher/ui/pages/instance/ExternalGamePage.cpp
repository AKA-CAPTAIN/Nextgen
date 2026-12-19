// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "ExternalGamePage.h"

#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "minecraft/ExternalGameInstance.h"

ExternalGamePage::ExternalGamePage(BaseInstance* instance, QWidget* parent) : QWidget(parent), m_instance(instance)
{
    auto* layout = new QVBoxLayout(this);

    auto* intro = new QLabel(tr("Arguments and paths accept {instanceDir} and {mcDir}. "
                                "Environment variables use one KEY=value pair per line."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    layout->addLayout(form);

    auto* exeRow = new QHBoxLayout();
    m_executable = new QLineEdit(instance->settings()->get("ExternalExecutable").toString(), this);
    auto* browse = new QPushButton(tr("Browse..."), this);
    exeRow->addWidget(m_executable, 1);
    exeRow->addWidget(browse);
    form->addRow(tr("Executable"), exeRow);

    m_arguments = new QLineEdit(instance->settings()->get("ExternalArguments").toString(), this);
    form->addRow(tr("Arguments"), m_arguments);

    m_workDir = new QLineEdit(instance->settings()->get("ExternalWorkDir").toString(), this);
    m_workDir->setPlaceholderText(tr("Leave empty for {mcDir}"));
    form->addRow(tr("Working directory"), m_workDir);

    m_gameDir = new QLineEdit(instance->settings()->get("ExternalGameDir").toString(), this);
    m_gameDir->setPlaceholderText(tr("Leave empty for the instance folder"));
    form->addRow(tr("Game directory"), m_gameDir);

    m_environment = new QPlainTextEdit(instance->settings()->get("ExternalEnv").toString(), this);
    form->addRow(tr("Environment"), m_environment);

    layout->addStretch(1);

    connect(browse, &QPushButton::clicked, this, [this] {
        const QString path = QFileDialog::getOpenFileName(this, tr("Choose executable"), m_executable->text());
        if (!path.isEmpty()) {
            m_executable->setText(path);
        }
    });
}

bool ExternalGamePage::apply()
{
    auto* settings = m_instance->settings();
    settings->set("ExternalExecutable", m_executable->text().trimmed());
    settings->set("ExternalArguments", m_arguments->text());
    settings->set("ExternalWorkDir", m_workDir->text().trimmed());
    settings->set("ExternalGameDir", m_gameDir->text().trimmed());
    settings->set("ExternalEnv", m_environment->toPlainText());
    return true;
}
