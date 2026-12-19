// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "NextgenTheme.h"

#include <QObject>

NextgenTheme::NextgenTheme(QString id, QString name, bool dark, QColor accent)
    : m_id(std::move(id)), m_name(std::move(name)), m_dark(dark), m_accent(accent), m_palette(makePalette(dark, accent))
{
}

QString NextgenTheme::tooltip()
{
    return QObject::tr("Nextgen theme: %1").arg(m_name);
}

QColor NextgenTheme::fadeColor()
{
    return m_dark ? m_palette.color(QPalette::Window) : QColor(Qt::white);
}

QPalette NextgenTheme::makePalette(bool dark, const QColor& accent)
{
    QPalette p;
    if (dark) {
        const QColor window(24, 26, 32);
        const QColor base(18, 20, 25);
        const QColor alternate(30, 33, 41);
        const QColor text(228, 232, 240);
        const QColor button(36, 40, 49);
        const QColor muted(140, 148, 166);

        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, alternate);
        p.setColor(QPalette::ToolTipBase, window);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::PlaceholderText, muted);
        p.setColor(QPalette::Button, button);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::white);
        p.setColor(QPalette::Link, accent);
        p.setColor(QPalette::Highlight, accent);
        p.setColor(QPalette::HighlightedText, QColor(12, 14, 18));
        p.setColor(QPalette::Light, button.lighter(135));
        p.setColor(QPalette::Midlight, button.lighter(115));
        p.setColor(QPalette::Mid, button.darker(115));
        p.setColor(QPalette::Dark, button.darker(140));
        p.setColor(QPalette::Shadow, QColor(0, 0, 0));
    } else {
        const QColor window(246, 247, 251);
        const QColor base(255, 255, 255);
        const QColor alternate(238, 240, 246);
        const QColor text(30, 32, 40);
        const QColor button(235, 237, 244);
        const QColor muted(120, 126, 140);

        p.setColor(QPalette::Window, window);
        p.setColor(QPalette::WindowText, text);
        p.setColor(QPalette::Base, base);
        p.setColor(QPalette::AlternateBase, alternate);
        p.setColor(QPalette::ToolTipBase, base);
        p.setColor(QPalette::ToolTipText, text);
        p.setColor(QPalette::Text, text);
        p.setColor(QPalette::PlaceholderText, muted);
        p.setColor(QPalette::Button, button);
        p.setColor(QPalette::ButtonText, text);
        p.setColor(QPalette::BrightText, Qt::black);
        p.setColor(QPalette::Link, accent.darker(115));
        p.setColor(QPalette::Highlight, accent);
        p.setColor(QPalette::HighlightedText, QColor(12, 14, 18));
        p.setColor(QPalette::Light, Qt::white);
        p.setColor(QPalette::Midlight, button.lighter(108));
        p.setColor(QPalette::Mid, button.darker(108));
        p.setColor(QPalette::Dark, button.darker(125));
        p.setColor(QPalette::Shadow, QColor(120, 120, 120));
    }

    const QColor disabled = dark ? QColor(110, 116, 130) : QColor(150, 150, 150);
    p.setColor(QPalette::Disabled, QPalette::WindowText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Text, disabled);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, disabled);
    p.setColor(QPalette::Disabled, QPalette::Highlight, dark ? QColor(60, 64, 76) : QColor(210, 212, 220));
    p.setColor(QPalette::Disabled, QPalette::HighlightedText, dark ? QColor(160, 166, 180) : QColor(120, 120, 120));
    return p;
}
