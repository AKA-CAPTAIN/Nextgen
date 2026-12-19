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
#include <QHash>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QVector>

#include "tasks/Task.h"

struct PerfModDef {
    QString slug;
    QString name;
    QString description;
    QStringList loaders;
};

struct PerfModVersion {
    QString slug;
    QString name;
    QString description;
    QString version;
    QString fileName;
    QString downloadUrl;
    QString sha1;
};

struct PerfModInstallEntry {
    QString file;
    QString sha1;
    QString slug;
};

namespace PerfModInjection {

/// The curated performance mods that support a given loader ("fabric",
/// "quilt", "forge", "neoforge"). Empty for loaders we have no picks for.
QVector<PerfModDef> catalogFor(const QString& loader);

/// Picks the newest compatible file from a Modrinth /project/<slug>/version
/// response. Returns an empty version name when nothing fits.
PerfModVersion parseModrinthVersions(const QString& slug, const QByteArray& response);

/// The mods folder of an instance, or an empty string when it has none.
QString modsDirOf(const QString& instanceRoot);

/// Manifest of files this feature installed, so "remove injected" only ever
/// touches files we put there.
QVector<PerfModInstallEntry> readInstalled(const QString& instanceRoot);
bool writeInstalled(const QString& instanceRoot, const QVector<PerfModInstallEntry>& entries);

/// Removes every file listed in the manifest and the manifest itself.
/// Returns the number of files deleted, or -1 when there was no manifest.
int removeInjected(const QString& instanceRoot, const QString& modsDir);

bool verifySha1(const QString& path, const QString& expected);

}  // namespace PerfModInjection

/// Looks up the newest build of every candidate on Modrinth. Missing or failed
/// lookups are skipped; the dialog shows what was found.
class PerfModResolverTask : public Task {
    Q_OBJECT

   public:
    PerfModResolverTask(QString loader, QString minecraft, QVector<PerfModDef> candidates, QObject* parent = nullptr);

    QVector<PerfModVersion> resolved() const { return m_resolved; }

   protected:
    void executeTask() override;

   private:
    void startNext();
    void requestFinished(int index);

    QString m_loader;
    QString m_minecraft;
    QVector<PerfModDef> m_candidates;
    QVector<PerfModVersion> m_resolved;
    int m_index = 0;
    Task::Ptr m_job;
    QByteArray* m_response = nullptr;
};

/// Downloads selected performance mods to a temporary folder, verifies every
/// SHA-1, then copies them into the mods folder and records them in the
/// manifest.
class PerfModInstallTask : public Task {
    Q_OBJECT

   public:
    PerfModInstallTask(QString instanceRoot, QString modsDir, QVector<PerfModVersion> selected, QObject* parent = nullptr);

   protected:
    void executeTask() override;

   private:
    void startNextDownload();
    void finishInstall();

    QString m_instanceRoot;
    QString m_modsDir;
    QVector<PerfModVersion> m_selected;
    QVector<QString> m_tempPaths;
    int m_downloadIndex = 0;
    Task::Ptr m_job;
    QTemporaryDir m_tempDir;
};
