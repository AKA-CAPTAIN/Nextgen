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

#include <QString>

/// Undoable fixes for the problems InstanceHealth reports.
namespace InstanceHealthFix {

/// The mods folder of an instance, or an empty string when it has none.
QString modsDir(const QString& instanceDir);

/// Renames <mods>/<relative>.jar to <relative>.jar.disabled.
/// Returns the disabled path, or an empty string on failure.
QString disableModFile(const QString& instanceDir, const QString& relative);

/// The inverse: renames a .disabled file back.
bool enableModFile(const QString& instanceDir, const QString& disabledRelative);

}  // namespace InstanceHealthFix
