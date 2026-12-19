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

#include <QColor>
#include <QPalette>

#include "ITheme.h"

/**
 * A built-in theme made from a dark or light base plus one accent color.
 * Used for the Nextgen theme gallery (dark, light and accent variants).
 */
class NextgenTheme : public ITheme {
   public:
    NextgenTheme(QString id, QString name, bool dark, QColor accent);

    QString id() override { return m_id; }
    QString name() override { return m_name; }
    QString tooltip() override;
    bool hasStyleSheet() override { return false; }
    QString appStyleSheet() override { return {}; }
    QString qtTheme() override { return "Fusion"; }
    QPalette colorScheme() override { return m_palette; }
    QColor fadeColor() override;
    double fadeAmount() override { return m_dark ? 0.25 : 0.12; }

    static QPalette makePalette(bool dark, const QColor& accent);

   private:
    QString m_id;
    QString m_name;
    bool m_dark;
    QColor m_accent;
    QPalette m_palette;
};
