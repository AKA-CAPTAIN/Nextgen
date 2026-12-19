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

#include <QImage>
#include <QSize>
#include <QString>

/// Local skins and capes for offline profiles.
namespace SkinStorage {

struct SkinInfo {
    bool valid = false;
    bool slim = false;    // Alex-style 3px arms
    bool legacy = false;  // old 64x32 format
    QSize size;
};

/// Checks the image dimensions and reads the arm style.
SkinInfo inspectSkin(const QImage& image);

/// Both accept classic (64x32), modern (64x64) and HD multiples.
bool isValidCape(const QImage& image);

/// Files live under <dir>/<profileId>.png (skin) and <dir>/<profileId>-cape.png.
bool saveSkin(const QString& dir, const QString& profileId, const QImage& image);
QImage loadSkin(const QString& dir, const QString& profileId);
bool saveCape(const QString& dir, const QString& profileId, const QImage& image);
QImage loadCape(const QString& dir, const QString& profileId);

}  // namespace SkinStorage
