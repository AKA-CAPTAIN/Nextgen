// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackUpgradeResolver.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>

#include "Version.h"
#include "health/InstanceHealth.h"
#include "modplatform/helpers/HashUtils.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "modplatform/modrinth/ModrinthPackIndex.h"
#include "tasks/ConcurrentTask.h"

namespace PackUpgradeResolver {

QVector<PackModEntry> scanMods(const QString& modsDir)
{
    QVector<PackModEntry> mods;
    const QDir dir(modsDir);
    const auto jars = dir.entryInfoList({ "*.jar" }, QDir::Files, QDir::Name);
    mods.reserve(jars.size());
    for (const QFileInfo& jar : jars) {
        PackModEntry entry;
        entry.file = jar.fileName();
        const InstanceHealth::ModMeta meta = InstanceHealth::readModMeta(jar.absoluteFilePath());
        entry.modId = meta.id;
        entry.name = meta.name.isEmpty() ? jar.completeBaseName() : meta.name;
        entry.version = meta.version;
        mods.append(entry);
    }
    return mods;
}

QHash<QString, PackResolvedVersion> parseModrinthResponse(const QByteArray& response, const QString& loader)
{
    QHash<QString, PackResolvedVersion> out;
    const auto doc = QJsonDocument::fromJson(response);
    if (!doc.isObject()) {
        return out;
    }
    const auto root = doc.object();
    for (auto it = root.constBegin(); it != root.constEnd(); ++it) {
        const auto obj = it.value().toObject();
        if (obj.isEmpty()) {
            continue;
        }
        const auto parsed = Modrinth::loadIndexedPackVersion(obj, "sha1", loader);
        if (!parsed) {
            continue;
        }
        const auto& version = parsed.value();
        if (version.downloadUrl.isEmpty()) {
            continue;
        }
        PackResolvedVersion resolved;
        resolved.version = version.versionNumber.isEmpty() ? version.version : version.versionNumber;
        resolved.file = version.fileName;
        resolved.downloadUrl = version.downloadUrl;
        resolved.hash = version.hash;
        resolved.hashType = version.hashType;
        out.insert(it.key(), resolved);
    }
    return out;
}

}  // namespace PackUpgradeResolver

PackUpgradeResolverTask::PackUpgradeResolverTask(QVector<PackModEntry> mods, const QString& modsDir, PackTarget target, QObject* parent)
    : Task(parent), m_mods(std::move(mods)), m_modsDir(modsDir), m_target(std::move(target))
{}

void PackUpgradeResolverTask::executeTask()
{
    if (m_mods.isEmpty()) {
        emitSucceeded();
        return;
    }
    setStatus(tr("Hashing installed mods..."));
    auto hashers = makeShared<ConcurrentTask>(tr("Hash mods"), 4);
    for (int i = 0; i < m_mods.size(); ++i) {
        const QString path = QDir(m_modsDir).filePath(m_mods[i].file);
        auto hasher = Hashing::createHasher(path, QStringLiteral("sha1"));
        if (!hasher) {
            continue;
        }
        connect(hasher.get(), &Hashing::Hasher::resultsReady, this, [this, i](const QString& hash) { m_hashByIndex.insert(i, hash); });
        hashers->addTask(hasher);
    }
    m_job = hashers;
    connect(hashers.get(), &Task::finished, this, &PackUpgradeResolverTask::hashesDone);
    hashers->start();
}

void PackUpgradeResolverTask::hashesDone()
{
    m_job.reset();
    QStringList hashes;
    for (auto it = m_hashByIndex.constBegin(); it != m_hashByIndex.constEnd(); ++it) {
        m_mods[it.key()].hash = it.value();
        hashes << it.value();
    }
    hashes.removeDuplicates();
    if (hashes.isEmpty()) {
        m_plan = PackUpgradePlanner::buildPlan(m_mods, m_target, {});
        emitSucceeded();
        return;
    }

    setStatus(tr("Resolving mod versions on Modrinth..."));
    std::optional<ModPlatform::ModLoaderTypes> loaders;
    const auto loaderType = ModPlatform::getModLoaderFromString(m_target.loader);
    if (loaderType != ModPlatform::ModLoaderType::None) {
        loaders = ModPlatform::ModLoaderTypes(loaderType);
    }
    std::vector<Version> mcVersions = { Version(m_target.minecraft) };
    auto [job, response] = ModrinthAPI::get().latestVersions(hashes, "sha1", mcVersions, loaders);
    m_job = job;
    m_response = response;
    connect(job.get(), &Task::succeeded, this, &PackUpgradeResolverTask::versionsDone);
    connect(job.get(), &Task::failed, this, [this](const QString& reason) {
        m_job.reset();
        emitFailed(reason);
    });
    job->start();
}

void PackUpgradeResolverTask::versionsDone()
{
    const QByteArray response = m_response ? *m_response : QByteArray();
    m_job.reset();
    const auto resolved = PackUpgradeResolver::parseModrinthResponse(response, m_target.loader);
    const ModVersionResolver resolver = [&resolved](const PackModEntry& mod, const PackTarget&, PackResolvedVersion& out) -> bool {
        if (mod.hash.isEmpty() || !resolved.contains(mod.hash)) {
            return false;
        }
        out = resolved.value(mod.hash);
        return !out.version.isEmpty();
    };
    m_plan = PackUpgradePlanner::buildPlan(m_mods, m_target, resolver);
    emitSucceeded();
}
