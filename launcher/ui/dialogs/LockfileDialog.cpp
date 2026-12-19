// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "LockfileDialog.h"

#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "BaseInstance.h"
#include "FileSystem.h"
#include "instancetransfer/InstanceLockfile.h"

LockfileDialog::LockfileDialog(BaseInstance* instance, QWidget* parent) : QDialog(parent), m_instance(instance)
{
    setWindowTitle(tr("Lockfile - %1").arg(instance->name()));
    resize(720, 480);

    auto* layout = new QVBoxLayout(this);
    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    m_summary->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(m_summary);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({ tr("File"), tr("Mod"), tr("Version"), tr("SHA-256") });
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    layout->addWidget(m_table, 1);

    auto* buttons = new QHBoxLayout();
    auto* exportButton = new QPushButton(tr("Export lockfile..."), this);
    auto* importButton = new QPushButton(tr("Import lockfile..."), this);
    auto* closeButton = new QPushButton(tr("Close"), this);
    buttons->addWidget(exportButton);
    buttons->addWidget(importButton);
    buttons->addStretch(1);
    buttons->addWidget(closeButton);
    layout->addLayout(buttons);

    connect(exportButton, &QPushButton::clicked, this, &LockfileDialog::exportLockfile);
    connect(importButton, &QPushButton::clicked, this, &LockfileDialog::importLockfile);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);

    fill();
}

void LockfileDialog::fill()
{
    const auto lock = InstanceLockfileIO::create(m_instance->instanceRoot());

    QString loader = tr("vanilla");
    if (!lock.loader.isEmpty()) {
        loader = lock.loader + (lock.loaderVersion.isEmpty() ? QString() : " " + lock.loaderVersion);
    }
    QString summary = tr("Minecraft %1, loader %2, %3 pinned mod(s).")
                          .arg(lock.minecraft.isEmpty() ? tr("unknown") : lock.minecraft, loader)
                          .arg(lock.mods.size());
    if (!lock.java.isEmpty()) {
        summary += tr(" Java: %1.").arg(lock.java);
    }
    m_summary->setText(summary);

    m_table->setRowCount(lock.mods.size());
    for (int i = 0; i < lock.mods.size(); ++i) {
        const auto& mod = lock.mods[i];
        m_table->setItem(i, 0, new QTableWidgetItem(mod.file));
        m_table->setItem(i, 1, new QTableWidgetItem(mod.id));
        m_table->setItem(i, 2, new QTableWidgetItem(mod.version));
        m_table->setItem(i, 3, new QTableWidgetItem(mod.sha256.left(16) + "…"));
        m_table->item(i, 3)->setToolTip(mod.sha256);
    }
}

void LockfileDialog::exportLockfile()
{
    const QString defaultName = FS::RemoveInvalidFilenameChars(m_instance->name()) + "-lock.json";
    const QString path = QFileDialog::getSaveFileName(this, tr("Export lockfile"), FS::PathCombine(QDir::homePath(), defaultName),
                                                      tr("Lockfile (*.json);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    const auto lock = InstanceLockfileIO::create(m_instance->instanceRoot());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(InstanceLockfileIO::toJson(lock).toUtf8()) < 0) {
        QMessageBox::warning(this, tr("Export failed"), tr("Could not write %1").arg(path));
        return;
    }
    QMessageBox::information(this, tr("Lockfile exported"), tr("Saved %1 pinned mod(s) to %2.").arg(lock.mods.size()).arg(path));
}

void LockfileDialog::importLockfile()
{
    const QString path =
        QFileDialog::getOpenFileName(this, tr("Import lockfile"), QDir::homePath(), tr("Lockfile (*.json);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Import failed"), tr("Could not read %1").arg(path));
        return;
    }
    const auto lock = InstanceLockfileIO::fromJson(QString::fromUtf8(file.readAll()));
    if (lock.minecraft.isEmpty() && lock.mods.isEmpty()) {
        QMessageBox::warning(this, tr("Invalid lockfile"), tr("This file does not contain a valid Nextgen lockfile."));
        return;
    }

    const auto diff = InstanceLockfileIO::compare(m_instance->instanceRoot(), lock);
    QStringList lines;
    lines << tr("Lockfile wants Minecraft %1 (%2 %3) with %4 mod(s).")
                 .arg(lock.minecraft.isEmpty() ? tr("unknown") : lock.minecraft, lock.loader.isEmpty() ? tr("vanilla") : lock.loader,
                      lock.loaderVersion)
                 .arg(lock.mods.size());
    if (diff.missing.isEmpty() && diff.changed.isEmpty() && diff.extra.isEmpty()) {
        lines << tr("This instance matches the lockfile exactly.");
    } else {
        if (!diff.missing.isEmpty()) {
            lines << tr("Missing: %1").arg(diff.missing.join(", "));
        }
        if (!diff.changed.isEmpty()) {
            lines << tr("Changed: %1").arg(diff.changed.join(", "));
        }
        if (!diff.extra.isEmpty()) {
            lines << tr("Extra on disk: %1").arg(diff.extra.join(", "));
        }
    }
    lines << tr("The lockfile was also saved as nextgen-lock.json inside the instance.");

    QFile stored(QDir(m_instance->instanceRoot()).filePath("nextgen-lock.json"));
    if (stored.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        stored.write(InstanceLockfileIO::toJson(lock).toUtf8());
    }
    QMessageBox::information(this, tr("Lockfile comparison"), lines.join("\n"));
    fill();
}
