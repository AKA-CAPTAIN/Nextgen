// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackUpgradeTask.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include "Application.h"
#include "net/ApiRequest.h"
#include "net/ChecksumValidator.h"
#include "net/NetJob.h"

namespace {

QCryptographicHash::Algorithm hashAlgorithm(const QString& type)
{
    const QString name = type.toLower();
    if (name == "md4") {
        return QCryptographicHash::Md4;
    }
    if (name == "md5") {
        return QCryptographicHash::Md5;
    }
    if (name == "sha1") {
        return QCryptographicHash::Sha1;
    }
    if (name == "sha256") {
        return QCryptographicHash::Sha256;
    }
    if (name == "sha512") {
        return QCryptographicHash::Sha512;
    }
    return QCryptographicHash::Sha1;
}

}  // namespace

PackUpgradeTask::PackUpgradeTask(const QString& instanceRoot,
                                 const QString& modsDir,
                                 QVector<PackPlanItem> plan,
                                 PackUpgradeApply::MissingPolicy missingPolicy,
                                 QObject* parent)
    : Task(parent), m_instanceRoot(instanceRoot), m_modsDir(modsDir), m_plan(std::move(plan)), m_missingPolicy(missingPolicy)
{}

void PackUpgradeTask::executeTask()
{
    if (!m_tempDir.isValid()) {
        emitFailed(tr("Could not create a temporary folder for the downloads."));
        return;
    }
    for (int i = 0; i < m_plan.size(); ++i) {
        const auto& item = m_plan[i];
        if (item.action != PackPlanItem::Action::Change) {
            continue;
        }
        if (item.downloadUrl.isEmpty()) {
            emitFailed(tr("No download URL was found for %1.").arg(item.mod.name));
            return;
        }
        const QString file = QFileInfo(item.newFile.isEmpty() ? item.mod.file : item.newFile).fileName();
        m_downloads.append({ i, m_tempDir.filePath(QString("%1-%2").arg(i).arg(file)) });
    }
    setProgress(0, m_downloads.size());
    startNextDownload();
}

void PackUpgradeTask::startNextDownload()
{
    if (m_downloadIndex >= m_downloads.size()) {
        finishApply();
        return;
    }
    const auto& download = m_downloads[m_downloadIndex];
    const auto& item = m_plan[download.planIndex];
    setStatus(tr("Downloading %1...").arg(item.mod.name));

    auto job = makeShared<NetJob>(tr("Modpack upgrade download"), APPLICATION->network());
    job->setAskRetry(false);
    auto action = Net::ApiRequest::makeFile(item.downloadUrl, download.tempPath);
    if (!item.hashType.isEmpty() && !item.hash.isEmpty()) {
        action->addValidator(new Net::ChecksumValidator(hashAlgorithm(item.hashType), item.hash));
    }
    job->addNetAction(action);
    connect(job.get(), &NetJob::succeeded, this, [this] {
        ++m_downloadIndex;
        setProgress(m_downloadIndex, m_downloads.size());
        startNextDownload();
    });
    connect(job.get(), &NetJob::failed, this, [this](const QString& reason) {
        emitFailed(tr("Could not download %1: %2").arg(m_plan[m_downloads[m_downloadIndex].planIndex].mod.name, reason));
    });
    m_job = job;
    job->start();
}

void PackUpgradeTask::finishApply()
{
    m_job.reset();
    const PackUpgradeApply::FileFetcher fetcher = [this](const PackPlanItem& item, const QString& destination, QString& error) -> bool {
        const int index = static_cast<int>(&item - m_plan.constData());
        for (const auto& download : m_downloads) {
            if (download.planIndex != index) {
                continue;
            }
            QFile::remove(destination);
            if (!QFile::copy(download.tempPath, destination)) {
                error = tr("Could not copy the downloaded file for %1 into the mods folder.").arg(item.mod.name);
                return false;
            }
            return true;
        }
        error = tr("The downloaded file for %1 is missing.").arg(item.mod.name);
        return false;
    };
    m_result = PackUpgradeApply::apply(m_instanceRoot, m_modsDir, m_plan, m_missingPolicy, fetcher);
    if (m_result.ok) {
        emitSucceeded();
    } else {
        emitFailed(m_result.error);
    }
}
