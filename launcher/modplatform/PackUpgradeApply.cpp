// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackUpgradeApply.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "modplatform/PackRollback.h"

namespace {

// Remote metadata can contain whatever it wants; only the base name may be
// used to build a path inside the mods folder.
QString baseName(const QString& name)
{
    return QFileInfo(name).fileName();
}

}  // namespace

namespace PackUpgradeApply {

Result apply(const QString& instanceRoot,
             const QString& modsDir,
             const QVector<PackPlanItem>& plan,
             MissingPolicy missingPolicy,
             const FileFetcher& fetcher)
{
    Result result;
    if (plan.isEmpty()) {
        result.ok = true;
        return result;
    }

    const QString snapshot = PackRollback::createSnapshot(instanceRoot, "pack-upgrade");
    if (snapshot.isEmpty()) {
        result.error = QStringLiteral("Could not create the rollback snapshot.");
        return result;
    }
    result.snapshotDir = snapshot;

    const QDir mods(modsDir);
    QStringList created;
    QStringList movedToDisabled;

    auto fail = [&](const QString& message) {
        for (const QString& file : created) {
            QFile::remove(file);
        }
        for (const QString& file : movedToDisabled) {
            QFile::remove(file);
        }
        result.rolledBack = PackRollback::restoreSnapshot(instanceRoot, snapshot) >= 0;
        result.error = message;
        return result;
    };

    for (const auto& item : plan) {
        const QString oldFile = baseName(item.mod.file);
        const QString oldPath = mods.filePath(oldFile);
        switch (item.action) {
            case PackPlanItem::Action::Keep:
                break;
            case PackPlanItem::Action::Disable: {
                if (!QFileInfo::exists(oldPath)) {
                    break;
                }
                const QString disabledPath = oldPath + ".disabled";
                QFile::remove(disabledPath);
                if (!QFile::rename(oldPath, disabledPath)) {
                    return fail(QStringLiteral("Could not disable %1.").arg(oldFile));
                }
                movedToDisabled << disabledPath;
                ++result.disabled;
                break;
            }
            case PackPlanItem::Action::Missing: {
                if (!QFileInfo::exists(oldPath)) {
                    break;
                }
                if (missingPolicy == MissingPolicy::DisableOld) {
                    const QString disabledPath = oldPath + ".disabled";
                    QFile::remove(disabledPath);
                    if (!QFile::rename(oldPath, disabledPath)) {
                        return fail(QStringLiteral("Could not disable %1.").arg(oldFile));
                    }
                    movedToDisabled << disabledPath;
                    ++result.disabled;
                } else {
                    if (!QFile::remove(oldPath)) {
                        return fail(QStringLiteral("Could not remove %1.").arg(oldFile));
                    }
                    ++result.removed;
                }
                break;
            }
            case PackPlanItem::Action::Change: {
                const QString newFile = baseName(item.newFile.isEmpty() ? item.mod.file : item.newFile);
                if (newFile.isEmpty()) {
                    return fail(QStringLiteral("The resolver returned an empty file name for %1.").arg(item.mod.name));
                }
                const QString newPath = mods.filePath(newFile);
                const QString tempPath = newPath + ".nextgen-part";
                QFile::remove(tempPath);
                QString fetchError;
                if (!fetcher || !fetcher(item, tempPath, fetchError)) {
                    QFile::remove(tempPath);
                    return fail(fetchError.isEmpty() ? QStringLiteral("Could not download %1.").arg(newFile) : fetchError);
                }
                if ((QFileInfo::exists(oldPath) && !QFile::remove(oldPath)) || !QFile::rename(tempPath, newPath)) {
                    QFile::remove(tempPath);
                    return fail(QStringLiteral("Could not replace %1.").arg(oldFile));
                }
                created << newPath;
                ++result.changed;
                break;
            }
        }
    }

    result.ok = true;
    return result;
}

}  // namespace PackUpgradeApply
