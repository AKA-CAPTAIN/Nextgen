// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "ExternalGameDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "FileSystem.h"
#include "minecraft/ExternalGameInstance.h"

ExternalGameDialog::ExternalGameDialog(const QString& instancesRoot, QWidget* parent)
    : QDialog(parent), m_instancesRoot(instancesRoot), m_horizonPath(ExternalGameInstance::detectHorizonLauncher())
{
    setWindowTitle(tr("New external game"));
    resize(560, 420);

    auto* layout = new QVBoxLayout(this);

    auto* intro = new QLabel(tr("Launch any executable from the instance list. Its output is captured in the Console tab. "
                                "Arguments and paths accept {instanceDir} and {mcDir}."),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    layout->addLayout(form);

    m_preset = new QComboBox(this);
    m_preset->addItem(tr("Custom"));
    if (!m_horizonPath.isEmpty()) {
        m_preset->addItem(tr("Horizon (%1)").arg(m_horizonPath));
    }
    form->addRow(tr("Preset"), m_preset);

    m_name = new QLineEdit(this);
    m_name->setPlaceholderText(tr("My external game"));
    form->addRow(tr("Name"), m_name);

    auto* exeRow = new QHBoxLayout();
    m_executable = new QLineEdit(this);
    m_executable->setPlaceholderText(tr("/path/to/game or horizon-launcher"));
    auto* browse = new QPushButton(tr("Browse..."), this);
    exeRow->addWidget(m_executable, 1);
    exeRow->addWidget(browse);
    form->addRow(tr("Executable"), exeRow);

    m_arguments = new QLineEdit(this);
    m_arguments->setPlaceholderText(tr("--data-dir {mcDir}"));
    form->addRow(tr("Arguments"), m_arguments);

    m_workDir = new QLineEdit(this);
    m_workDir->setPlaceholderText(tr("Leave empty for {mcDir}"));
    form->addRow(tr("Working directory"), m_workDir);

    m_gameDir = new QLineEdit(this);
    m_gameDir->setPlaceholderText(tr("Leave empty for the instance folder"));
    form->addRow(tr("Game directory"), m_gameDir);

    m_environment = new QPlainTextEdit(this);
    m_environment->setPlaceholderText(tr("KEY=value, one per line"));
    m_environment->setMaximumHeight(90);
    form->addRow(tr("Environment"), m_environment);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, &ExternalGameDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_preset, qOverload<int>(&QComboBox::currentIndexChanged), this, &ExternalGameDialog::applyPreset);
    connect(browse, &QPushButton::clicked, this, &ExternalGameDialog::browseExecutable);
    connect(m_executable, &QLineEdit::textChanged, this, [this](const QString& text) {
        if (!m_name->text().trimmed().isEmpty()) {
            return;
        }
        if (ExternalGameInstance::isHorizonExecutable(text)) {
            m_name->setText("Horizon");
        }
    });
}

void ExternalGameDialog::applyPreset(int index)
{
    if (index <= 0 || m_horizonPath.isEmpty()) {
        return;
    }
    m_executable->setText(m_horizonPath);
    if (m_name->text().trimmed().isEmpty()) {
        m_name->setText("Horizon");
    }
}

void ExternalGameDialog::browseExecutable()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Choose executable"), m_executable->text());
    if (!path.isEmpty()) {
        m_executable->setText(path);
    }
}

void ExternalGameDialog::accept()
{
    const QString name = m_name->text().trimmed();
    const QString exe = m_executable->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(this, tr("Missing name"), tr("Please enter a name for the instance."));
        return;
    }
    if (exe.isEmpty()) {
        QMessageBox::warning(this, tr("Missing executable"), tr("Please choose the executable to launch."));
        return;
    }
    if (m_instancesRoot.isEmpty()) {
        QMessageBox::warning(this, tr("No instance folder"), tr("Could not determine the instance folder."));
        return;
    }

    const QString dirName = FS::DirNameFromString(name, { m_instancesRoot });
    const QString instanceDir = FS::PathCombine(m_instancesRoot, dirName);
    if (!ExternalGameInstance::writeInstanceConfig(instanceDir, name, exe, m_arguments->text(), m_workDir->text(), m_gameDir->text(),
                                                   m_environment->toPlainText())) {
        QMessageBox::warning(this, tr("Could not create instance"), tr("Failed to write the instance configuration."));
        return;
    }
    m_instanceDir = instanceDir;
    QDialog::accept();
}
