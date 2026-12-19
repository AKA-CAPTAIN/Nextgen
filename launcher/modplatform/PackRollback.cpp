// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackRollback.h"

#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

namespace {

const QStringList g_snapshotTargets = {
    "instance.cfg",
    "mmc-pack.json",
    "minecraft/mods",
    "minecraft/config",
    "minecraft/defaultconfigs",
};

QStringList filesOf(const QString& root, const QString& relative)
{
    const QString path = QDir(root).filePath(relative);
    const QFileInfo info(path);
    if (info.isFile()) {
        return { relative };
    }
    QStringList out;
    if (!info.isDir()) {
        return out;
    }
    QDirIterator it(path, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        out << QDir(root).relativeFilePath(it.next());
    }
    return out;
}

}  // namespace

namespace PackRollback {

QString createSnapshot(const QString& instanceRoot, const QString& reason)
{
    QStringList files;
    for (const auto& target : g_snapshotTargets) {
        files << filesOf(instanceRoot, target);
    }
    files.removeDuplicates();
    if (files.isEmpty()) {
        return {};
    }

    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd-hhmmss");
    const QString safeReason = reason.isEmpty() ? "manual" : reason;
    const QString snapshotDir = QDir(instanceRoot).filePath("backups/" + stamp + "-" + safeReason);
    if (!QDir().mkpath(snapshotDir)) {
        return {};
    }

    QJsonArray copied;
    for (const QString& relative : files) {
        const QString from = QDir(instanceRoot).filePath(relative);
        const QString to = QDir(snapshotDir).filePath(relative);
        QDir().mkpath(QFileInfo(to).absolutePath());
        if (QFile::copy(from, to)) {
            copied.append(relative);
        }
    }

    QJsonObject manifest;
    manifest["reason"] = safeReason;
    manifest["created"] = QDateTime::currentDateTime().toString(Qt::ISODate);
    manifest["files"] = copied;
    QFile out(QDir(snapshotDir).filePath("manifest.json"));
    if (out.open(QIODevice::WriteOnly)) {
        out.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
    }
    return copied.isEmpty() ? QString() : snapshotDir;
}

QStringList listSnapshots(const QString& instanceRoot)
{
    const QDir backups(QDir(instanceRoot).filePath("backups"));
    QStringList out;
    for (const auto& entry : backups.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::Reversed)) {
        if (QFileInfo::exists(backups.filePath(entry + "/manifest.json"))) {
            out << backups.filePath(entry);
        }
    }
    return out;
}

int restoreSnapshot(const QString& instanceRoot, const QString& snapshotDir)
{
    QFile manifestFile(QDir(snapshotDir).filePath("manifest.json"));
    if (!manifestFile.open(QIODevice::ReadOnly)) {
        return -1;
    }
    const auto manifest = QJsonDocument::fromJson(manifestFile.readAll()).object();
    QSet<QString> inSnapshot;
    for (const auto& entry : manifest.value("files").toArray()) {
        inSnapshot.insert(entry.toString());
    }

    // A snapshot stands for the exact old state, so files that appeared in the
    // tracked folders after it was taken have to go too.
    for (const auto& target : g_snapshotTargets) {
        for (const QString& relative : filesOf(instanceRoot, target)) {
            if (!inSnapshot.contains(relative)) {
                QFile::remove(QDir(instanceRoot).filePath(relative));
            }
        }
    }

    int restored = 0;
    for (const QString& relative : inSnapshot) {
        const QString from = QDir(snapshotDir).filePath(relative);
        const QString to = QDir(instanceRoot).filePath(relative);
        QDir().mkpath(QFileInfo(to).absolutePath());
        if (QFileInfo::exists(to)) {
            QFile::remove(to);
        }
        if (QFile::copy(from, to)) {
            ++restored;
        }
    }
    return restored;
}

}  // namespace PackRollback
