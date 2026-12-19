// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceConfigTransfer.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace {

const QStringList g_optionFiles = { "options.txt", "optionsof.txt", "optionsshaders.txt" };
const QStringList g_serverFiles = { "servers.dat", "servers.dat_old" };

QStringList filesIn(const QString& root, const QString& relative)
{
    QStringList out;
    const QDir dir(QDir(root).filePath(relative));
    if (!dir.exists()) {
        return out;
    }
    QDirIterator it(dir.absolutePath(), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString absolute = it.next();
        out << QDir(root).relativeFilePath(absolute);
    }
    return out;
}

QStringList selectedFiles(const QString& source, const ConfigTransferOptions& options)
{
    QStringList files;
    auto addFiles = [&files, &source](const QStringList& names) {
        for (const QString& name : names) {
            if (QFileInfo::exists(QDir(source).filePath(name))) {
                files << name;
            }
        }
    };
    auto addDir = [&files, &source](const QString& relative) { files << filesIn(source, relative); };

    if (options.gameOptions) addFiles(g_optionFiles);
    if (options.servers) addFiles(g_serverFiles);
    if (options.modConfigs) {
        addDir("config");
        addDir("defaultconfigs");
        addDir("kubejs/config");
    }
    if (options.resourcePacks) addDir("resourcepacks");
    if (options.shaderPacks) addDir("shaderpacks");
    if (options.screenshots) addDir("screenshots");
    if (options.mods) addDir("mods");
    files.removeDuplicates();
    files.sort();
    return files;
}

}  // namespace

namespace InstanceConfigTransfer {

TransferPlan plan(const QString& sourceGameDir, const QString& targetGameDir, const ConfigTransferOptions& options)
{
    TransferPlan result;
    for (const QString& relative : selectedFiles(sourceGameDir, options)) {
        result.toCopy << relative;
        if (QFileInfo::exists(QDir(targetGameDir).filePath(relative))) {
            result.conflicts << relative;
        }
    }
    return result;
}

QStringList execute(const QString& sourceGameDir, const QString& targetGameDir, const ConfigTransferOptions& options,
                    const QString& backupDir)
{
    QStringList copied;
    const TransferPlan p = plan(sourceGameDir, targetGameDir, options);
    for (const QString& relative : p.toCopy) {
        const QString source = QDir(sourceGameDir).filePath(relative);
        const QString target = QDir(targetGameDir).filePath(relative);
        const bool exists = QFileInfo::exists(target);
        if (exists && !options.overwrite) {
            continue;
        }
        QDir().mkpath(QFileInfo(target).absolutePath());
        if (exists) {
            if (!backupDir.isEmpty()) {
                const QString backup = QDir(backupDir).filePath(relative);
                QDir().mkpath(QFileInfo(backup).absolutePath());
                QFile::remove(backup);
                QFile::copy(target, backup);
            }
            QFile::remove(target);
        }
        if (QFile::copy(source, target)) {
            copied << relative;
        }
    }
    return copied;
}

}  // namespace InstanceConfigTransfer
