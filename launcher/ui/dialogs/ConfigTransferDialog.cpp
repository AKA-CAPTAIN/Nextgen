// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "ConfigTransferDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

#include "BaseInstance.h"
#include "instancetransfer/InstanceConfigTransfer.h"

ConfigTransferDialog::ConfigTransferDialog(BaseInstance* source, const QList<BaseInstance*>& targets, QWidget* parent)
    : QDialog(parent), m_source(source), m_targets(targets)
{
    setWindowTitle(tr("Copy settings to another instance"));
    setMinimumWidth(420);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(tr("Copy the in-game settings and mod configs of <b>%1</b> to:").arg(source->name()), this));

    m_targetCombo = new QComboBox(this);
    for (auto* instance : targets) {
        m_targetCombo->addItem(instance->name());
    }
    layout->addWidget(m_targetCombo);

    auto* form = new QFormLayout();
    m_gameOptions = new QCheckBox(tr("Game options (options.txt: FOV, keybinds, ...)"), this);
    m_gameOptions->setChecked(true);
    m_modConfigs = new QCheckBox(tr("Mod configs (config/, defaultconfigs/)"), this);
    m_modConfigs->setChecked(true);
    m_servers = new QCheckBox(tr("Server list (servers.dat)"), this);
    m_servers->setChecked(true);
    m_resourcePacks = new QCheckBox(tr("Resource packs"), this);
    m_shaderPacks = new QCheckBox(tr("Shader packs"), this);
    m_screenshots = new QCheckBox(tr("Screenshots"), this);
    m_mods = new QCheckBox(tr("Mod files themselves (mods/)"), this);
    m_overwrite = new QCheckBox(tr("Overwrite files that already exist (a backup is kept)"), this);
    m_overwrite->setChecked(true);

    for (auto* box : { m_gameOptions, m_modConfigs, m_servers, m_resourcePacks, m_shaderPacks, m_screenshots, m_mods, m_overwrite }) {
        form->addRow(box);
    }
    layout->addLayout(form);

    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setWordWrap(true);
    m_summaryLabel->setText(tr("Existing files in the target are backed up before being replaced."));
    layout->addWidget(m_summaryLabel);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Copy"));
    connect(buttons, &QDialogButtonBox::accepted, this, &ConfigTransferDialog::performTransfer);
    connect(buttons, &QDialogButtonBox::rejected, this, &ConfigTransferDialog::reject);
    layout->addWidget(buttons);
}

ConfigTransferOptions ConfigTransferDialog::chosenOptions() const
{
    ConfigTransferOptions options;
    options.gameOptions = m_gameOptions->isChecked();
    options.modConfigs = m_modConfigs->isChecked();
    options.servers = m_servers->isChecked();
    options.resourcePacks = m_resourcePacks->isChecked();
    options.shaderPacks = m_shaderPacks->isChecked();
    options.screenshots = m_screenshots->isChecked();
    options.mods = m_mods->isChecked();
    options.overwrite = m_overwrite->isChecked();
    return options;
}

BaseInstance* ConfigTransferDialog::selectedTarget() const
{
    const int index = m_targetCombo->currentIndex();
    return (index >= 0 && index < m_targets.size()) ? m_targets[index] : nullptr;
}

void ConfigTransferDialog::performTransfer()
{
    auto* target = selectedTarget();
    if (!target) {
        reject();
        return;
    }
    const auto options = chosenOptions();
    const auto plan = InstanceConfigTransfer::plan(m_source->gameRoot(), target->gameRoot(), options);
    if (plan.toCopy.isEmpty()) {
        QMessageBox::information(this, tr("Nothing to copy"), tr("None of the selected files exist in the source instance."));
        return;
    }
    const QString backupDir =
        QDir(target->gameRoot()).filePath("config-transfer-backup-" + QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss"));
    const auto copied = InstanceConfigTransfer::execute(m_source->gameRoot(), target->gameRoot(), options, backupDir);

    QMessageBox::information(
        this, tr("Copy finished"),
        tr("%1 file(s) copied to %2.\\n\\nFiles that were replaced are saved in:\\n%3")
            .arg(copied.size())
            .arg(target->name(), backupDir));
    accept();
}
