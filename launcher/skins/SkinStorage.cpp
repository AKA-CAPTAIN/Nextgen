// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "SkinStorage.h"

#include <QDir>

namespace SkinStorage {

SkinInfo inspectSkin(const QImage& image)
{
    SkinInfo info;
    if (image.isNull()) {
        return info;
    }
    const QSize size = image.size();
    if (size.width() < 64 || size.width() % 64 != 0) {
        return info;
    }
    if (size.height() != size.width() && size.height() * 2 != size.width()) {
        return info;
    }
    info.valid = true;
    info.size = size;
    info.legacy = size.height() * 2 == size.width();
    if (!info.legacy) {
        // The slim arm is 3 pixels wide, so this spot of the arm is empty.
        const int scale = size.width() / 64;
        info.slim = image.pixelColor(54 * scale, 20 * scale).alpha() == 0;
    }
    return info;
}

bool isValidCape(const QImage& image)
{
    if (image.isNull()) {
        return false;
    }
    const QSize size = image.size();
    // Vanilla capes are 64x32 (or 22x17 historically); HD ones are multiples.
    return size.width() >= 64 && size.width() % 64 == 0 && size.height() == size.width() / 2;
}

bool saveSkin(const QString& dir, const QString& profileId, const QImage& image)
{
    if (!inspectSkin(image).valid || profileId.isEmpty()) {
        return false;
    }
    if (!QDir().mkpath(dir)) {
        return false;
    }
    return image.save(QDir(dir).filePath(profileId + ".png"), "PNG");
}

QImage loadSkin(const QString& dir, const QString& profileId)
{
    QImage image;
    image.load(QDir(dir).filePath(profileId + ".png"));
    return image;
}

bool saveCape(const QString& dir, const QString& profileId, const QImage& image)
{
    if (!isValidCape(image) || profileId.isEmpty()) {
        return false;
    }
    if (!QDir().mkpath(dir)) {
        return false;
    }
    return image.save(QDir(dir).filePath(profileId + "-cape.png"), "PNG");
}

QImage loadCape(const QString& dir, const QString& profileId)
{
    QImage image;
    image.load(QDir(dir).filePath(profileId + "-cape.png"));
    return image;
}

}  // namespace SkinStorage
