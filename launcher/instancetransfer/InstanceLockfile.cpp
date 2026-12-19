// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceLockfile.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace {

QString hashFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(&file);
    return QString::fromLatin1(hash.result().toHex());
}

QString modsDirOf(const QString& instanceRoot)
{
    const QString modern = QDir(instanceRoot).filePath("minecraft/mods");
    if (QDir(modern).exists()) {
        return modern;
    }
    return QDir(instanceRoot).filePath(".minecraft/mods");
}

}  // namespace

namespace InstanceLockfileIO {

InstanceLockfile create(const QString& instanceRoot)
{
    InstanceLockfile lock;
    QFile pack(QDir(instanceRoot).filePath("mmc-pack.json"));
    if (pack.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(pack.readAll());
        for (const auto& component : doc.object().value("components").toArray()) {
            const auto obj = component.toObject();
            const QString uid = obj.value("uid").toString();
            const QString version = obj.value("version").toString();
            if (uid == "net.minecraft") {
                lock.minecraft = version;
            } else if (uid == "net.fabricmc.fabric-loader") {
                lock.loader = "fabric";
                lock.loaderVersion = version;
            } else if (uid == "org.quiltmc.quilt-loader") {
                lock.loader = "quilt";
                lock.loaderVersion = version;
            } else if (uid == "net.neoforged") {
                lock.loader = "neoforge";
                lock.loaderVersion = version;
            } else if (uid == "net.minecraftforge") {
                lock.loader = "forge";
                lock.loaderVersion = version;
            }
        }
    }

    QFile config(QDir(instanceRoot).filePath("instance.cfg"));
    if (config.open(QIODevice::ReadOnly)) {
        const QString text = QString::fromUtf8(config.readAll());
        for (const QString& line : text.split('\n')) {
            if (line.startsWith("JavaVersion=")) {
                lock.java = line.mid(QStringLiteral("JavaVersion=").size()).trimmed();
            } else if (lock.java.isEmpty() && line.startsWith("JavaPath=")) {
                lock.java = line.mid(QStringLiteral("JavaPath=").size()).trimmed();
            }
        }
    }

    const QDir mods(modsDirOf(instanceRoot));
    if (mods.exists()) {
        for (const auto& info : mods.entryInfoList({ "*.jar" }, QDir::Files, QDir::Name)) {
            LockfileMod mod;
            mod.file = info.fileName();
            mod.sha256 = hashFile(info.absoluteFilePath());
            lock.mods.append(mod);
        }
    }
    return lock;
}

QString toJson(const InstanceLockfile& lock)
{
    QJsonArray mods;
    for (const auto& mod : lock.mods) {
        QJsonObject obj;
        obj["file"] = mod.file;
        obj["id"] = mod.id;
        obj["version"] = mod.version;
        obj["sha256"] = mod.sha256;
        mods.append(obj);
    }
    QJsonObject root;
    root["format"] = 1;
    root["minecraft"] = lock.minecraft;
    root["loader"] = lock.loader;
    root["loaderVersion"] = lock.loaderVersion;
    root["java"] = lock.java;
    root["mods"] = mods;
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

InstanceLockfile fromJson(const QString& text)
{
    InstanceLockfile lock;
    const auto root = QJsonDocument::fromJson(text.toUtf8()).object();
    lock.minecraft = root.value("minecraft").toString();
    lock.loader = root.value("loader").toString();
    lock.loaderVersion = root.value("loaderVersion").toString();
    lock.java = root.value("java").toString();
    for (const auto& entry : root.value("mods").toArray()) {
        const auto obj = entry.toObject();
        lock.mods.append(
            { obj.value("file").toString(), obj.value("id").toString(), obj.value("version").toString(), obj.value("sha256").toString() });
    }
    return lock;
}

bool write(const QString& instanceRoot, const InstanceLockfile& lock)
{
    QFile file(QDir(instanceRoot).filePath("nextgen-lock.json"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    file.write(toJson(lock).toUtf8());
    return true;
}

InstanceLockfile read(const QString& instanceRoot)
{
    QFile file(QDir(instanceRoot).filePath("nextgen-lock.json"));
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return fromJson(QString::fromUtf8(file.readAll()));
}

Diff compare(const QString& instanceRoot, const InstanceLockfile& lock)
{
    Diff diff;
    const QDir mods(modsDirOf(instanceRoot));
    const InstanceLockfile current = create(instanceRoot);
    QMap<QString, QString> onDisk;
    for (const auto& mod : current.mods) {
        onDisk[mod.file] = mod.sha256;
    }
    QMap<QString, QString> expected;
    for (const auto& mod : lock.mods) {
        expected[mod.file] = mod.sha256;
    }
    for (auto it = expected.cbegin(); it != expected.cend(); ++it) {
        if (!onDisk.contains(it.key())) {
            diff.missing << it.key();
        } else if (onDisk[it.key()] != it.value()) {
            diff.changed << it.key();
        }
    }
    for (auto it = onDisk.cbegin(); it != onDisk.cend(); ++it) {
        if (!expected.contains(it.key())) {
            diff.extra << it.key();
        }
    }
    return diff;
}

QString anonymizeLog(const QString& text, const QString& username, const QString& homePath)
{
    QString out = text;
    if (!homePath.isEmpty()) {
        out.replace(homePath, "~");
    }
    if (!username.isEmpty()) {
        out.replace(QRegularExpression(QRegularExpression::escape(username)), "<user>");
    }
    static const QRegularExpression uuid("[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}");
    out.replace(uuid, "<uuid>");
    static const QRegularExpression ip("\\b\\d{1,3}(?:\\.\\d{1,3}){3}\\b");
    out.replace(ip, "<ip>");
    static const QRegularExpression email("[\\w.+-]+@[\\w-]+\\.[\\w.]+");
    out.replace(email, "<email>");
    static const QRegularExpression bearer("(?i)\\bBearer\\s+[A-Za-z0-9._~+/-]+=*");
    out.replace(bearer, "Bearer <token>");
    static const QRegularExpression jwt("\\b[A-Za-z0-9_-]{16,}\\.[A-Za-z0-9_-]{10,}\\.[A-Za-z0-9_-]{10,}\\b");
    out.replace(jwt, "<token>");
    static const QRegularExpression tokenField(
        "(?i)\\b(access[_ ]?token|refresh[_ ]?token|session[_ ]?token|client[_ ]?token|authorization)\\s*[:=]\\s*[^\\s,;]+");
    out.replace(tokenField, "\\1=<token>");
    return out;
}

}  // namespace InstanceLockfileIO
