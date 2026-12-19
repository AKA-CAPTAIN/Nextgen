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

#include <QByteArray>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>

struct HealthFinding {
    enum class Level { Info, Warning, Critical };

    Level level = Level::Info;
    QString id;
    QString title;
    QString detail;
    /// Mod files a fix can act on, relative to the mods folder. Normally the
    /// files a fix would disable; for "enable-mods" the disabled files.
    QStringList fixableFiles;
    /// A follow-up action the UI can offer: "java", "memory" or "enable-mods".
    QString action;
};

namespace InstanceHealth {

struct ModMeta {
    QString id;
    QString name;
    QString version;
    QString minecraftRequirement;
};

/// Inspects one instance folder (instance.cfg, mmc-pack.json, mods/) and
/// returns everything that looks wrong. Never touches the network.
QVector<HealthFinding> checkInstance(const QString& instanceDir);

/// Reads id/name/version of a mod jar from its fabric.mod.json or
/// quilt.mod.json. Returns an empty ModMeta when the jar has no usable metadata.
ModMeta readModMeta(const QString& jarPath, QString* error = nullptr);

// Pure helpers, exposed for the unit tests.
ModMeta parseFabricMetadata(const QByteArray& json);
int requiredJavaMajor(const QString& mcVersion);
int parseJavaMajor(const QString& versionOutput);
bool rangeAllows(const QString& requirement, const QString& version);
QVector<HealthFinding> duplicateModFindings(const QMap<QString, QStringList>& modIds);
QVector<HealthFinding> knownConflictFindings(const QMap<QString, QStringList>& modIds);
QVector<HealthFinding> analyzeCrashReport(const QString& text);

}  // namespace InstanceHealth
