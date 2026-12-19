// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PerfModDialog.h"

#include <QDir>
#include <QFile>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "BaseInstance.h"

namespace {

struct InstanceTarget {
    QString minecraft;
    QString loader;
};

InstanceTarget readTarget(const QString& instanceRoot)
{
    InstanceTarget target;
    QFile pack(QDir(instanceRoot).filePath("mmc-pack.json"));
    if (!pack.open(QIODevice::ReadOnly)) {
        return target;
    }
    const auto doc = QJsonDocument::fromJson(pack.readAll());
    for (const auto& component : doc.object().value("components").toArray()) {
        const auto obj = component.toObject();
        const QString uid = obj.value("uid").toString();
        if (uid == "net.minecraft") {
            target.minecraft = obj.value("version").toString();
        } else if (uid == "net.fabricmc.fabric-loader") {
            target.loader = "fabric";
        } else if (uid == "org.quiltmc.quilt-loader") {
            target.loader = "quilt";
        } else if (uid == "net.neoforged") {
            target.loader = "neoforge";
        } else if (uid == "net.minecraftforge") {
            target.loader = "forge";
        }
    }
    return target;
}

}  // namespace

PerfModDialog::PerfModDialog(BaseInstance* instance, QWidget* parent) : QDialog(parent), m_instance(instance)
{
    setWindowTitle(tr("Recommended performance mods - %1").arg(instance->name()));
    resize(760, 520);

    auto* layout = new QVBoxLayout(this);
    const auto target = readTarget(instance->instanceRoot());
    m_loader = target.loader;
    m_minecraft = target.minecraft;
    m_candidates = PerfModInjection::catalogFor(m_loader);

    const QString loaderName = m_loader.isEmpty() ? tr("No loader") : m_loader;
    auto* intro = new QLabel(tr("Picks for Minecraft %1 (%2). Nothing is installed until you choose it here. "
                                "Every download is checked against its Modrinth SHA-1 hash.")
                                 .arg(m_minecraft.isEmpty() ? tr("unknown") : m_minecraft, loaderName),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    m_status = new QLabel(this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({ tr("Install"), tr("Mod"), tr("Why"), tr("Version") });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table, 1);

    auto* buttons = new QHBoxLayout();
    m_refreshButton = new QPushButton(tr("Refresh list"), this);
    connect(m_refreshButton, &QPushButton::clicked, this, &PerfModDialog::startLookup);
    buttons->addWidget(m_refreshButton);
    m_installButton = new QPushButton(tr("Install selected"), this);
    connect(m_installButton, &QPushButton::clicked, this, &PerfModDialog::installSelected);
    buttons->addWidget(m_installButton);
    m_removeButton = new QPushButton(tr("Remove all injected"), this);
    connect(m_removeButton, &QPushButton::clicked, this, &PerfModDialog::removeInjected);
    buttons->addWidget(m_removeButton);
    buttons->addStretch();
    m_closeButton = new QPushButton(tr("Close"), this);
    connect(m_closeButton, &QPushButton::clicked, this, &QDialog::accept);
    buttons->addWidget(m_closeButton);
    layout->addLayout(buttons);

    updateButtons();
    if (m_candidates.isEmpty()) {
        m_status->setText(tr("Performance mod picks are only available for Fabric, Quilt, Forge and NeoForge instances."));
    } else {
        startLookup();
    }
}

void PerfModDialog::startLookup()
{
    m_busy = true;
    m_resolved.clear();
    m_table->setRowCount(0);
    m_status->setText(tr("Looking up compatible builds on Modrinth..."));
    updateButtons();

    auto* task = new PerfModResolverTask(m_loader, m_minecraft, m_candidates, this);
    connect(task, &Task::succeeded, this, [this, task] {
        m_resolved = task->resolved();
        task->deleteLater();
        m_busy = false;
        fillTable();
        if (m_resolved.isEmpty()) {
            m_status->setText(tr("No compatible builds were found (or Modrinth could not be reached)."));
        } else {
            m_status->setText(tr("Found %1 of %2 recommended mods. Untick anything you do not want, then install.")
                                  .arg(m_resolved.size())
                                  .arg(m_candidates.size()));
        }
        updateButtons();
    });
    connect(task, &Task::failed, this, [this, task](const QString& reason) {
        task->deleteLater();
        m_busy = false;
        m_status->setText(tr("Lookup failed: %1").arg(reason));
        updateButtons();
    });
    task->start();
}

void PerfModDialog::fillTable()
{
    m_table->setRowCount(m_resolved.size());
    for (int row = 0; row < m_resolved.size(); ++row) {
        const auto& mod = m_resolved[row];
        auto* check = new QTableWidgetItem();
        check->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        check->setCheckState(Qt::Checked);
        m_table->setItem(row, 0, check);
        m_table->setItem(row, 1, new QTableWidgetItem(mod.name));
        m_table->setItem(row, 2, new QTableWidgetItem(mod.description));
        m_table->setItem(row, 3, new QTableWidgetItem(mod.version));
    }
}

void PerfModDialog::installSelected()
{
    QVector<PerfModVersion> selected;
    for (int row = 0; row < m_resolved.size(); ++row) {
        auto* check = m_table->item(row, 0);
        if (check && check->checkState() == Qt::Checked) {
            selected.append(m_resolved[row]);
        }
    }
    if (selected.isEmpty()) {
        m_status->setText(tr("Tick at least one mod to install."));
        return;
    }
    m_busy = true;
    m_status->setText(tr("Downloading and verifying %1 mod(s)...").arg(selected.size()));
    updateButtons();

    auto* task =
        new PerfModInstallTask(m_instance->instanceRoot(), PerfModInjection::modsDirOf(m_instance->instanceRoot()), selected, this);
    connect(task, &Task::succeeded, this, [this, task, count = selected.size()] {
        task->deleteLater();
        m_busy = false;
        m_status->setText(tr("Installed %1 performance mod(s). Restart the game to use them.").arg(count));
        updateButtons();
    });
    connect(task, &Task::failed, this, [this, task](const QString& reason) {
        task->deleteLater();
        m_busy = false;
        m_status->setText(tr("Install failed: %1").arg(reason));
        updateButtons();
    });
    task->start();
}

void PerfModDialog::removeInjected()
{
    if (QMessageBox::question(this, tr("Remove injected mods"),
                              tr("Remove every mod installed through this panel? Files you added yourself are not touched.")) !=
        QMessageBox::Yes) {
        return;
    }
    const QString modsDir = PerfModInjection::modsDirOf(m_instance->instanceRoot());
    const int removed = PerfModInjection::removeInjected(m_instance->instanceRoot(), modsDir);
    if (removed < 0) {
        m_status->setText(tr("There are no injected mods to remove."));
    } else {
        m_status->setText(tr("Removed %1 injected mod(s).").arg(removed));
    }
    updateButtons();
}

void PerfModDialog::updateButtons()
{
    m_refreshButton->setEnabled(!m_busy && !m_candidates.isEmpty());
    m_installButton->setEnabled(!m_busy && !m_resolved.isEmpty());
    m_removeButton->setEnabled(!m_busy && !PerfModInjection::readInstalled(m_instance->instanceRoot()).isEmpty());
    m_closeButton->setEnabled(!m_busy);
}
