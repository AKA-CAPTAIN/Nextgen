// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "OfflineSkinApply.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QRegularExpression>

namespace {

const char* g_loadListEntry = "LocalSkin";

QString localSkinRoot(const QString& gameDir)
{
    return QDir(gameDir).filePath("CustomSkinLoader/LocalSkin");
}

QString configPath(const QString& gameDir)
{
    return QDir(gameDir).filePath("CustomSkinLoader/CustomSkinLoader.json");
}

QJsonObject localSkinEntry()
{
    QJsonObject entry;
    entry["name"] = g_loadListEntry;
    entry["type"] = "Legacy";
    entry["checkPNG"] = false;
    entry["skin"] = "LocalSkin/skins/{USERNAME}.png";
    entry["model"] = "auto";
    entry["cape"] = "LocalSkin/capes/{USERNAME}.png";
    entry["elytra"] = "LocalSkin/elytras/{USERNAME}.png";
    return entry;
}

bool writeConfig(const QString& gameDir, QString* error)
{
    const QString path = configPath(gameDir);
    QFile file(path);
    if (file.exists() && !file.open(QIODevice::ReadOnly)) {
        if (error) {
            *error = QObject::tr("Could not read %1").arg(path);
        }
        return false;
    }
    QJsonObject root;
    if (file.isOpen()) {
        root = QJsonDocument::fromJson(file.readAll()).object();
        file.close();
    }
    if (root.isEmpty()) {
        root["version"] = "15.0.0";
        root["enable"] = true;
    }
    auto list = root.value("loadlist").toArray();
    bool hasLocal = false;
    for (const auto& item : list) {
        if (item.toObject().value("name").toString() == g_loadListEntry) {
            hasLocal = true;
            break;
        }
    }
    if (!hasLocal) {
        QJsonArray updated;
        updated.append(localSkinEntry());
        for (const auto& item : list) {
            updated.append(item);
        }
        list = updated;
    }
    root["loadlist"] = list;

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (error) {
            *error = QObject::tr("Could not create %1").arg(QFileInfo(path).absolutePath());
        }
        return false;
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QObject::tr("Could not write %1").arg(path);
        }
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

}  // namespace

namespace OfflineSkinApply {

bool isSafeUsername(const QString& username)
{
    static const QRegularExpression valid("^[A-Za-z0-9_]{1,64}$");
    return valid.match(username).hasMatch();
}

bool writeCustomSkinLoader(const QString& gameDir, const QString& username, const QImage& skin, const QImage& cape, QString* error)
{
    if (gameDir.isEmpty()) {
        if (error) {
            *error = QObject::tr("The game folder is empty.");
        }
        return false;
    }
    if (!isSafeUsername(username)) {
        if (error) {
            *error = QObject::tr("The player name contains characters that cannot be used for local skin files.");
        }
        return false;
    }
    if (!skin.isNull() && !QDir().mkpath(QDir(localSkinRoot(gameDir)).filePath("skins"))) {
        if (error) {
            *error = QObject::tr("Could not create the CustomSkinLoader folder.");
        }
        return false;
    }
    if (!skin.isNull() && !skin.save(QDir(localSkinRoot(gameDir)).filePath("skins/" + username + ".png"), "PNG")) {
        if (error) {
            *error = QObject::tr("Could not save the skin for CustomSkinLoader.");
        }
        return false;
    }
    const QString capePath = QDir(localSkinRoot(gameDir)).filePath("capes/" + username + ".png");
    if (!cape.isNull()) {
        if (!QDir().mkpath(QFileInfo(capePath).absolutePath()) || !cape.save(capePath, "PNG")) {
            if (error) {
                *error = QObject::tr("Could not save the cape for CustomSkinLoader.");
            }
            return false;
        }
    } else {
        QFile::remove(capePath);
    }
    return writeConfig(gameDir, error);
}

bool clearCustomSkinLoader(const QString& gameDir, const QString& username, QString* error)
{
    if (!isSafeUsername(username)) {
        if (error) {
            *error = QObject::tr("The player name cannot be used for local skin files.");
        }
        return false;
    }
    QFile::remove(QDir(localSkinRoot(gameDir)).filePath("skins/" + username + ".png"));
    QFile::remove(QDir(localSkinRoot(gameDir)).filePath("capes/" + username + ".png"));
    QFile file(configPath(gameDir));
    if (!file.exists() || !file.open(QIODevice::ReadOnly)) {
        return true;
    }
    auto root = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    auto list = root.value("loadlist").toArray();
    QJsonArray filtered;
    for (const auto& item : list) {
        if (item.toObject().value("name").toString() != g_loadListEntry) {
            filtered.append(item);
        }
    }
    root["loadlist"] = filtered;
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QObject::tr("Could not update %1").arg(configPath(gameDir));
        }
        return false;
    }
    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

}  // namespace OfflineSkinApply
