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

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>

NextgenTheme::NextgenTheme(QString id, QString name, bool dark, QColor accent)
    : m_id(std::move(id)), m_name(std::move(name)), m_dark(dark), m_accent(accent), m_palette(makePalette(dark, accent))
{}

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

NextgenThemeSpec NextgenTheme::defaultSpec(bool dark, const QColor& accent)
{
    NextgenThemeSpec spec;
    spec.dark = dark;
    spec.accent = accent;
    const QPalette palette = makePalette(dark, accent);
    spec.window = palette.color(QPalette::Window);
    spec.base = palette.color(QPalette::Base);
    spec.text = palette.color(QPalette::Text);
    spec.button = palette.color(QPalette::Button);
    return spec;
}

QJsonObject NextgenTheme::buildThemeJson(const NextgenThemeSpec& spec)
{
    QJsonObject colors;
    colors["Window"] = spec.window.name();
    colors["WindowText"] = spec.text.name();
    colors["Base"] = spec.base.name();
    colors["AlternateBase"] = (spec.dark ? spec.window.lighter(115) : spec.base.darker(104)).name();
    colors["ToolTipBase"] = spec.base.name();
    colors["ToolTipText"] = spec.text.name();
    colors["Text"] = spec.text.name();
    colors["Button"] = spec.button.name();
    colors["ButtonText"] = spec.text.name();
    colors["BrightText"] = (spec.dark ? QColor(Qt::white) : QColor(Qt::black)).name();
    colors["Link"] = spec.accent.name();
    colors["Highlight"] = spec.accent.name();
    colors["HighlightedText"] = (spec.accent.lightness() < 140 ? QColor(Qt::white) : QColor(12, 14, 18)).name();
    colors["fadeColor"] = (spec.dark ? spec.window : QColor(Qt::white)).name();
    colors["fadeAmount"] = spec.dark ? 0.25 : 0.12;

    QJsonObject root;
    root["name"] = spec.name;
    root["widgets"] = "Fusion";
    root["qssFilePath"] = "themeStyle.css";
    root["colors"] = colors;
    return root;
}

QString NextgenTheme::buildStyleSheet(const NextgenThemeSpec& spec)
{
    int padX = 8;
    int padY = 4;
    if (spec.density <= 0) {
        padX = 6;
        padY = 2;
    } else if (spec.density >= 2) {
        padX = 11;
        padY = 6;
    }
    const int radius = qBound(0, spec.cornerRadius, 20);
    QString qss;
    if (!spec.fontFamily.isEmpty()) {
        qss += QString("QWidget { font-family: \"%1\"; font-size: %2pt; }\n").arg(spec.fontFamily).arg(qBound(7, spec.fontSize, 24));
    }
    qss += QString(
               "QPushButton, QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QTimeEdit {\n"
               "    padding: %1px %2px;\n"
               "    border-radius: %3px;\n"
               "}\n"
               "QPushButton { min-height: 20px; }\n"
               "QToolButton { padding: %4px; border-radius: %5px; }\n"
               "QGroupBox { border-radius: %6px; margin-top: 10px; padding-top: 8px; }\n")
               .arg(padY)
               .arg(padX)
               .arg(radius)
               .arg(qMax(2, padY - 1))
               .arg(qMax(0, radius - 2))
               .arg(radius);
    return qss;
}

bool NextgenTheme::saveCustomTheme(const QString& themesRoot, const NextgenThemeSpec& spec, QString* error)
{
    if (themesRoot.isEmpty()) {
        if (error) {
            *error = QObject::tr("Theme folder is not available.");
        }
        return false;
    }
    const QString dirPath = QDir(themesRoot).filePath("nextgen-custom");
    if (!QDir().mkpath(dirPath)) {
        if (error) {
            *error = QObject::tr("Could not create %1").arg(dirPath);
        }
        return false;
    }

    QFile jsonFile(QDir(dirPath).filePath("theme.json"));
    if (!jsonFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QObject::tr("Could not write %1").arg(jsonFile.fileName());
        }
        return false;
    }
    jsonFile.write(QJsonDocument(buildThemeJson(spec)).toJson(QJsonDocument::Indented));
    jsonFile.close();

    QFile qssFile(QDir(dirPath).filePath("themeStyle.css"));
    if (!qssFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) {
            *error = QObject::tr("Could not write %1").arg(qssFile.fileName());
        }
        return false;
    }
    qssFile.write(buildStyleSheet(spec).toUtf8());
    return true;
}
