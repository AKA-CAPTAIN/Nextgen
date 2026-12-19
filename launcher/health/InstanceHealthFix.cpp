// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceHealthFix.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace InstanceHealthFix {

QString modsDir(const QString& instanceDir)
{
    const QDir root(instanceDir);
    const QString modern = root.filePath("minecraft/mods");
    if (QDir(modern).exists()) {
        return modern;
    }
    const QString legacy = root.filePath(".minecraft/mods");
    if (QDir(legacy).exists()) {
        return legacy;
    }
    return {};
}

QString disableModFile(const QString& instanceDir, const QString& relative)
{
    const QString dir = modsDir(instanceDir);
    if (dir.isEmpty()) {
        return {};
    }
    const QString from = QDir(dir).filePath(relative);
    const QString to = from + ".disabled";
    if (!QFileInfo::exists(from)) {
        return {};
    }
    if (QFileInfo::exists(to)) {
        return {};
    }
    if (!QFile::rename(from, to)) {
        return {};
    }
    return relative + ".disabled";
}

bool enableModFile(const QString& instanceDir, const QString& disabledRelative)
{
    const QString dir = modsDir(instanceDir);
    if (dir.isEmpty() || !disabledRelative.endsWith(".disabled")) {
        return false;
    }
    const QString from = QDir(dir).filePath(disabledRelative);
    const QString to = from.chopped(QString(".disabled").size());
    if (!QFileInfo::exists(from) || QFileInfo::exists(to)) {
        return false;
    }
    return QFile::rename(from, to);
}

}  // namespace InstanceHealthFix
