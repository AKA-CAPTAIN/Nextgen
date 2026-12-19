// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PerfModInjection.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QUrlQuery>

#include "Application.h"
#include "BuildConfig.h"
#include "net/ApiRequest.h"
#include "net/ChecksumValidator.h"
#include "net/NetJob.h"

namespace {

QString manifestPath(const QString& instanceRoot)
{
    return QDir(instanceRoot).filePath("nextgen-perf-mods.json");
}

}  // namespace

namespace PerfModInjection {

QVector<PerfModDef> catalogFor(const QString& loader)
{
    static const QVector<PerfModDef> catalog = {
        { "sodium", "Sodium", "Modern rendering engine, the biggest FPS win on Fabric", { "fabric", "quilt", "neoforge" } },
        { "lithium", "Lithium", "Speeds up game logic and chunk ticking", { "fabric", "quilt", "neoforge" } },
        { "ferrite-core", "FerriteCore", "Cuts memory use of models and block states", { "fabric", "quilt", "forge", "neoforge" } },
        { "immediatelyfast", "ImmediatelyFast", "Batches immediate-mode rendering", { "fabric", "quilt", "neoforge" } },
        { "entityculling", "Entity Culling", "Skips rendering entities you cannot see", { "fabric", "quilt", "forge", "neoforge" } },
        { "krypton", "Krypton", "Optimises the network stack", { "fabric", "quilt", "neoforge" } },
        { "modernfix", "ModernFix", "Load-time, memory and startup fixes for modded games", { "fabric", "quilt", "forge", "neoforge" } },
        { "embeddium", "Embeddium", "Sodium-style renderer for Forge and NeoForge", { "forge", "neoforge" } },
        { "c2me-fabric", "C2ME", "Multithreaded chunk generation", { "fabric", "quilt" } },
    };
    QVector<PerfModDef> out;
    for (const auto& mod : catalog) {
        if (mod.loaders.contains(loader)) {
            out.append(mod);
        }
    }
    return out;
}

PerfModVersion parseModrinthVersions(const QString& slug, const QByteArray& response)
{
    PerfModVersion out;
    out.slug = slug;
    const auto doc = QJsonDocument::fromJson(response);
    if (!doc.isArray()) {
        return out;
    }
    for (const auto& entry : doc.array()) {
        const auto obj = entry.toObject();
        const auto files = obj.value("files").toArray();
        QJsonObject chosen;
        for (const auto& file : files) {
            const auto fileObj = file.toObject();
            if (fileObj.value("primary").toBool()) {
                chosen = fileObj;
                break;
            }
        }
        if (chosen.isEmpty() && !files.isEmpty()) {
            chosen = files.first().toObject();
        }
        if (chosen.isEmpty()) {
            continue;
        }
        const QString url = chosen.value("url").toString();
        const QString fileName = QFileInfo(chosen.value("filename").toString()).fileName();
        const QString sha1 = chosen.value("hashes").toObject().value("sha1").toString();
        if (url.isEmpty() || fileName.isEmpty() || sha1.isEmpty()) {
            continue;
        }
        out.name = obj.value("name").toString();
        out.version = obj.value("version_number").toString();
        if (out.version.isEmpty()) {
            out.version = out.name;
        }
        out.fileName = fileName;
        out.downloadUrl = url;
        out.sha1 = sha1;
        return out;
    }
    return out;
}

QString modsDirOf(const QString& instanceRoot)
{
    const QDir root(instanceRoot);
    for (const char* candidate : { "minecraft/mods", ".minecraft/mods" }) {
        const QString path = root.filePath(candidate);
        if (QDir(path).exists()) {
            return path;
        }
    }
    return {};
}

QVector<PerfModInstallEntry> readInstalled(const QString& instanceRoot)
{
    QVector<PerfModInstallEntry> entries;
    QFile file(manifestPath(instanceRoot));
    if (!file.open(QIODevice::ReadOnly)) {
        return entries;
    }
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    for (const auto& item : root.value("mods").toArray()) {
        const auto obj = item.toObject();
        const QString name = obj.value("file").toString();
        if (name.isEmpty()) {
            continue;
        }
        entries.append({ name, obj.value("sha1").toString(), obj.value("slug").toString() });
    }
    return entries;
}

bool writeInstalled(const QString& instanceRoot, const QVector<PerfModInstallEntry>& entries)
{
    QJsonArray mods;
    for (const auto& entry : entries) {
        QJsonObject obj;
        obj["file"] = entry.file;
        obj["sha1"] = entry.sha1;
        obj["slug"] = entry.slug;
        mods.append(obj);
    }
    QJsonObject root;
    root["format"] = 1;
    root["mods"] = mods;
    QFile file(manifestPath(instanceRoot));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    return file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) >= 0;
}

int removeInjected(const QString& instanceRoot, const QString& modsDir)
{
    QFile manifest(manifestPath(instanceRoot));
    if (!manifest.exists()) {
        return -1;
    }
    int removed = 0;
    for (const auto& entry : readInstalled(instanceRoot)) {
        const QString name = QFileInfo(entry.file).fileName();
        if (name.isEmpty() || name != entry.file) {
            continue;
        }
        const QString path = QDir(modsDir).filePath(name);
        if (QFileInfo::exists(path) && QFile::remove(path)) {
            ++removed;
        }
    }
    manifest.remove();
    return removed;
}

bool verifySha1(const QString& path, const QString& expected)
{
    if (expected.isEmpty()) {
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    QCryptographicHash hash(QCryptographicHash::Sha1);
    if (!hash.addData(&file)) {
        return false;
    }
    return QString::fromLatin1(hash.result().toHex()).compare(expected, Qt::CaseInsensitive) == 0;
}

}  // namespace PerfModInjection

PerfModResolverTask::PerfModResolverTask(QString loader, QString minecraft, QVector<PerfModDef> candidates, QObject* parent)
    : Task(parent), m_loader(std::move(loader)), m_minecraft(std::move(minecraft)), m_candidates(std::move(candidates))
{}

void PerfModResolverTask::executeTask()
{
    if (m_candidates.isEmpty()) {
        emitSucceeded();
        return;
    }
    setStatus(tr("Looking up performance mods on Modrinth..."));
    startNext();
}

void PerfModResolverTask::startNext()
{
    if (m_index >= m_candidates.size()) {
        m_job.reset();
        emitSucceeded();
        return;
    }
    const auto& candidate = m_candidates[m_index];
    setStatus(tr("Looking up %1...").arg(candidate.name));

    QUrl url(BuildConfig.MODRINTH_PROD_URL + "/project/" + candidate.slug + "/version");
    QUrlQuery query;
    query.addQueryItem("loaders", QString("[\"%1\"]").arg(m_loader));
    query.addQueryItem("game_versions", QString("[\"%1\"]").arg(m_minecraft));
    url.setQuery(query);

    auto job = makeShared<NetJob>(tr("Performance mod lookup"), APPLICATION->network());
    job->setAskRetry(false);
    auto [action, response] = Net::ApiRequest::makeByteArray(url);
    job->addNetAction(action);
    const int index = m_index;
    m_response = response;
    m_job = job;
    connect(job.get(), &NetJob::succeeded, this, [this, index] { requestFinished(index); });
    connect(job.get(), &NetJob::failed, this, [this, index] {
        m_job.reset();
        m_index = index + 1;
        startNext();
    });
    job->start();
}

void PerfModResolverTask::requestFinished(int index)
{
    const QByteArray response = m_response ? *m_response : QByteArray();
    m_job.reset();
    const auto version = PerfModInjection::parseModrinthVersions(m_candidates[index].slug, response);
    if (!version.version.isEmpty()) {
        PerfModVersion resolved = version;
        resolved.name = m_candidates[index].name;
        resolved.description = m_candidates[index].description;
        m_resolved.append(resolved);
    }
    m_index = index + 1;
    startNext();
}

PerfModInstallTask::PerfModInstallTask(QString instanceRoot, QString modsDir, QVector<PerfModVersion> selected, QObject* parent)
    : Task(parent), m_instanceRoot(std::move(instanceRoot)), m_modsDir(std::move(modsDir)), m_selected(std::move(selected))
{}

void PerfModInstallTask::executeTask()
{
    if (m_selected.isEmpty()) {
        emitSucceeded();
        return;
    }
    if (!m_tempDir.isValid()) {
        emitFailed(tr("Could not create a temporary folder for the downloads."));
        return;
    }
    m_tempPaths.resize(m_selected.size());
    for (int i = 0; i < m_selected.size(); ++i) {
        m_tempPaths[i] = m_tempDir.filePath(QString("%1-%2").arg(i).arg(m_selected[i].fileName));
    }
    setProgress(0, m_selected.size());
    startNextDownload();
}

void PerfModInstallTask::startNextDownload()
{
    if (m_downloadIndex >= m_selected.size()) {
        finishInstall();
        return;
    }
    const auto& mod = m_selected[m_downloadIndex];
    if (mod.downloadUrl.isEmpty() || mod.sha1.isEmpty()) {
        emitFailed(tr("No verified download is available for %1.").arg(mod.name));
        return;
    }
    setStatus(tr("Downloading %1...").arg(mod.name));
    auto job = makeShared<NetJob>(tr("Performance mod download"), APPLICATION->network());
    job->setAskRetry(false);
    auto action = Net::ApiRequest::makeFile(mod.downloadUrl, m_tempPaths[m_downloadIndex]);
    action->addValidator(new Net::ChecksumValidator(QCryptographicHash::Sha1, mod.sha1));
    job->addNetAction(action);
    connect(job.get(), &NetJob::succeeded, this, [this] {
        ++m_downloadIndex;
        setProgress(m_downloadIndex, m_selected.size());
        startNextDownload();
    });
    connect(job.get(), &NetJob::failed, this,
            [this](const QString& reason) { emitFailed(tr("Could not download %1: %2").arg(m_selected[m_downloadIndex].name, reason)); });
    m_job = job;
    job->start();
}

void PerfModInstallTask::finishInstall()
{
    m_job.reset();
    if (m_modsDir.isEmpty()) {
        emitFailed(tr("This instance has no mods folder."));
        return;
    }
    QDir().mkpath(m_modsDir);
    auto manifest = PerfModInjection::readInstalled(m_instanceRoot);
    QStringList copied;
    for (int i = 0; i < m_selected.size(); ++i) {
        const auto& mod = m_selected[i];
        const QString name = QFileInfo(mod.fileName).fileName();
        if (name.isEmpty() || name != mod.fileName) {
            emitFailed(tr("The file name for %1 is not safe to use.").arg(mod.name));
            return;
        }
        const QString destination = QDir(m_modsDir).filePath(name);
        if (!PerfModInjection::verifySha1(destination, mod.sha1)) {
            QFile::remove(destination);
            if (!QFile::copy(m_tempPaths[i], destination)) {
                for (const QString& path : copied) {
                    QFile::remove(path);
                }
                emitFailed(tr("Could not copy %1 into the mods folder.").arg(mod.name));
                return;
            }
            if (!PerfModInjection::verifySha1(destination, mod.sha1)) {
                QFile::remove(destination);
                for (const QString& path : copied) {
                    QFile::remove(path);
                }
                emitFailed(tr("The downloaded file for %1 failed verification.").arg(mod.name));
                return;
            }
            copied.append(destination);
        }
        for (int j = manifest.size() - 1; j >= 0; --j) {
            if (manifest[j].file == name) {
                manifest.removeAt(j);
            }
        }
        manifest.append({ name, mod.sha1, mod.slug });
    }
    if (!PerfModInjection::writeInstalled(m_instanceRoot, manifest)) {
        emitFailed(tr("Could not save the list of injected mods."));
        return;
    }
    setProgress(m_selected.size(), m_selected.size());
    emitSucceeded();
}
