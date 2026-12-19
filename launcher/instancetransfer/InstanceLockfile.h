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

#include <QString>
#include <QVector>

/// One mod pinned by name, version and content hash.
struct LockfileMod {
    QString file;
    QString id;
    QString version;
    QString sha256;
};

/// A reproducible description of an instance: version, loader, exact mods.
struct InstanceLockfile {
    QString minecraft;
    QString loader;
    QString loaderVersion;
    QString java;
    QVector<LockfileMod> mods;
};

namespace InstanceLockfileIO {

/// Reads mmc-pack.json and hashes every mod jar of the instance.
InstanceLockfile create(const QString& instanceRoot);

QString toJson(const InstanceLockfile& lock);
InstanceLockfile fromJson(const QString& text);

bool write(const QString& instanceRoot, const InstanceLockfile& lock);
InstanceLockfile read(const QString& instanceRoot);

/// Compares a lockfile with what is on disk.
struct Diff {
    QStringList missing;  // in the lockfile, absent on disk
    QStringList changed;  // present but the hash differs
    QStringList extra;    // on disk, not in the lockfile
};
Diff compare(const QString& instanceRoot, const InstanceLockfile& lock);

/// Removes personal data from a log before sharing it.
QString anonymizeLog(const QString& text, const QString& username, const QString& homePath);

}  // namespace InstanceLockfileIO
