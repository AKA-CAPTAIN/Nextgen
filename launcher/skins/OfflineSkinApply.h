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
#include <QString>
#include <QStringList>

/// Explicit, opt-in ways to make a locally stored skin visible in game.
namespace OfflineSkinApply {

/// Writes the skin (and cape, when valid) into a game directory in the layout
/// CustomSkinLoader reads, and makes sure LocalSkin is first in its config.
/// Returns false and sets error when the username is not a safe file name or
/// the files could not be written.
bool writeCustomSkinLoader(const QString& gameDir,
                           const QString& username,
                           const QImage& skin,
                           const QImage& cape,
                           QString* error = nullptr);

/// Removes the LocalSkin entry from a CustomSkinLoader config and deletes the
/// local skin/cape files written for this username.
bool clearCustomSkinLoader(const QString& gameDir, const QString& username, QString* error = nullptr);

/// True when every character of the name can safely be part of a file name.
bool isSafeUsername(const QString& username);

}  // namespace OfflineSkinApply
