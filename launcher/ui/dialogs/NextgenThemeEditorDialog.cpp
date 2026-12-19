// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "NextgenThemeEditorDialog.h"

#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFontComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include "Application.h"
#include "FileSystem.h"
#include "settings/SettingsObject.h"
#include "ui/themes/ThemeManager.h"

namespace {

void paintSwatch(QPushButton* button, const QColor& color)
{
    button->setText(color.name());
    button->setStyleSheet(QString("background-color: %1; color: %2;").arg(color.name(), color.lightness() < 128 ? "#ffffff" : "#000000"));
}

}  // namespace

NextgenThemeEditorDialog::NextgenThemeEditorDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Theme editor"));
    resize(720, 560);
    buildUi();
    loadSpec(NextgenTheme::defaultSpec(false, QColor("#7c5cff")));
}

void NextgenThemeEditorDialog::buildUi()
{
    auto* root = new QVBoxLayout(this);

    auto* form = new QFormLayout();
    root->addLayout(form);

    m_name = new QLineEdit(this);
    form->addRow(tr("Name"), m_name);

    m_dark = new QCheckBox(tr("Dark base"), this);
    form->addRow(QString(), m_dark);

    auto* colorsRow = new QHBoxLayout();
    m_windowColor = new QPushButton(this);
    m_baseColor = new QPushButton(this);
    m_textColor = new QPushButton(this);
    m_buttonColor = new QPushButton(this);
    m_accentColor = new QPushButton(this);
    for (auto* button : { m_windowColor, m_baseColor, m_textColor, m_buttonColor, m_accentColor }) {
        button->setMinimumHeight(28);
        colorsRow->addWidget(button);
    }
    form->addRow(tr("Window / Base / Text / Button / Accent"), colorsRow);

    m_font = new QFontComboBox(this);
    form->addRow(tr("Font"), m_font);

    m_fontSize = new QSpinBox(this);
    m_fontSize->setRange(7, 24);
    form->addRow(tr("Font size"), m_fontSize);

    auto* radiusRow = new QHBoxLayout();
    m_radius = new QSlider(Qt::Horizontal, this);
    m_radius->setRange(0, 20);
    m_radiusValue = new QLabel(this);
    m_radiusValue->setMinimumWidth(28);
    radiusRow->addWidget(m_radius, 1);
    radiusRow->addWidget(m_radiusValue);
    form->addRow(tr("Corner radius"), radiusRow);

    m_density = new QComboBox(this);
    m_density->addItem(tr("Compact"));
    m_density->addItem(tr("Normal"));
    m_density->addItem(tr("Comfortable"));
    form->addRow(tr("Density"), m_density);

    m_preview = new QFrame(this);
    m_preview->setFrameShape(QFrame::StyledPanel);
    m_preview->setMinimumHeight(170);
    auto* previewLayout = new QVBoxLayout(m_preview);
    auto* previewTop = new QHBoxLayout();
    previewTop->addWidget(new QLabel(tr("Preview"), m_preview));
    previewTop->addStretch(1);
    auto* sampleCheck = new QCheckBox(tr("Enabled"), m_preview);
    sampleCheck->setChecked(true);
    previewTop->addWidget(sampleCheck);
    previewLayout->addLayout(previewTop);
    auto* sampleButtons = new QHBoxLayout();
    sampleButtons->addWidget(new QPushButton(tr("Play"), m_preview));
    sampleButtons->addWidget(new QPushButton(tr("Settings"), m_preview));
    auto* sampleCombo = new QComboBox(m_preview);
    sampleCombo->addItem(tr("Selected option"));
    sampleCombo->addItem(tr("Other option"));
    sampleButtons->addWidget(sampleCombo, 1);
    previewLayout->addLayout(sampleButtons);
    auto* sampleInput = new QLineEdit(m_preview);
    sampleInput->setPlaceholderText(tr("Type here to check text and field colors"));
    previewLayout->addWidget(sampleInput);
    root->addWidget(m_preview, 1);

    auto* actions = new QHBoxLayout();
    auto* systemButton = new QPushButton(tr("Import system palette"), this);
    auto* importButton = new QPushButton(tr("Import theme..."), this);
    auto* exportButton = new QPushButton(tr("Export theme..."), this);
    auto* applyButton = new QPushButton(tr("Apply and save"), this);
    auto* closeButton = new QPushButton(tr("Close"), this);
    actions->addWidget(systemButton);
    actions->addWidget(importButton);
    actions->addWidget(exportButton);
    actions->addStretch(1);
    actions->addWidget(applyButton);
    actions->addWidget(closeButton);
    root->addLayout(actions);

    connect(m_windowColor, &QPushButton::clicked, this, [this] {
        auto spec = currentSpec();
        pickColor(spec.window, tr("Window color"));
        if (spec.window.isValid()) {
            NextgenThemeSpec s = currentSpec();
            s.window = spec.window;
            loadSpec(s);
        }
    });
    connect(m_baseColor, &QPushButton::clicked, this, [this] {
        auto spec = currentSpec();
        pickColor(spec.base, tr("Base color"));
        if (spec.base.isValid()) {
            NextgenThemeSpec s = currentSpec();
            s.base = spec.base;
            loadSpec(s);
        }
    });
    connect(m_textColor, &QPushButton::clicked, this, [this] {
        auto spec = currentSpec();
        pickColor(spec.text, tr("Text color"));
        if (spec.text.isValid()) {
            NextgenThemeSpec s = currentSpec();
            s.text = spec.text;
            loadSpec(s);
        }
    });
    connect(m_buttonColor, &QPushButton::clicked, this, [this] {
        auto spec = currentSpec();
        pickColor(spec.button, tr("Button color"));
        if (spec.button.isValid()) {
            NextgenThemeSpec s = currentSpec();
            s.button = spec.button;
            loadSpec(s);
        }
    });
    connect(m_accentColor, &QPushButton::clicked, this, [this] {
        auto spec = currentSpec();
        pickColor(spec.accent, tr("Accent color"));
        if (spec.accent.isValid()) {
            NextgenThemeSpec s = currentSpec();
            s.accent = spec.accent;
            loadSpec(s);
        }
    });
    connect(m_radius, &QSlider::valueChanged, this, [this](int value) {
        m_radiusValue->setText(QString::number(value));
        updatePreview();
    });
    connect(m_dark, &QCheckBox::toggled, this, &NextgenThemeEditorDialog::updatePreview);
    connect(m_font, &QFontComboBox::currentFontChanged, this, &NextgenThemeEditorDialog::updatePreview);
    connect(m_fontSize, &QSpinBox::valueChanged, this, &NextgenThemeEditorDialog::updatePreview);
    connect(m_density, &QComboBox::currentIndexChanged, this, &NextgenThemeEditorDialog::updatePreview);
    connect(systemButton, &QPushButton::clicked, this, &NextgenThemeEditorDialog::importSystemPalette);
    connect(importButton, &QPushButton::clicked, this, &NextgenThemeEditorDialog::importTheme);
    connect(exportButton, &QPushButton::clicked, this, &NextgenThemeEditorDialog::exportTheme);
    connect(applyButton, &QPushButton::clicked, this, &NextgenThemeEditorDialog::apply);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
}

NextgenThemeSpec NextgenThemeEditorDialog::currentSpec() const
{
    NextgenThemeSpec spec;
    spec.name = m_name->text().trimmed().isEmpty() ? QString("Nextgen Custom") : m_name->text().trimmed();
    spec.dark = m_dark->isChecked();
    spec.fontFamily = m_font->currentFont().family();
    spec.fontSize = m_fontSize->value();
    spec.cornerRadius = m_radius->value();
    spec.density = m_density->currentIndex();
    spec.window = QColor(m_windowColor->text());
    spec.base = QColor(m_baseColor->text());
    spec.text = QColor(m_textColor->text());
    spec.button = QColor(m_buttonColor->text());
    spec.accent = QColor(m_accentColor->text());
    return spec;
}

void NextgenThemeEditorDialog::loadSpec(const NextgenThemeSpec& spec)
{
    m_name->setText(spec.name);
    m_dark->setChecked(spec.dark);
    paintSwatch(m_windowColor, spec.window);
    paintSwatch(m_baseColor, spec.base);
    paintSwatch(m_textColor, spec.text);
    paintSwatch(m_buttonColor, spec.button);
    paintSwatch(m_accentColor, spec.accent);
    if (!spec.fontFamily.isEmpty()) {
        m_font->setCurrentFont(QFont(spec.fontFamily));
    }
    m_fontSize->setValue(spec.fontSize);
    m_radius->setValue(spec.cornerRadius);
    m_radiusValue->setText(QString::number(spec.cornerRadius));
    m_density->setCurrentIndex(qBound(0, spec.density, 2));
    updatePreview();
}

void NextgenThemeEditorDialog::updatePreview()
{
    const auto spec = currentSpec();
    QPalette palette;
    palette.setColor(QPalette::Window, spec.window);
    palette.setColor(QPalette::WindowText, spec.text);
    palette.setColor(QPalette::Base, spec.base);
    palette.setColor(QPalette::AlternateBase, spec.base.darker(105));
    palette.setColor(QPalette::Text, spec.text);
    palette.setColor(QPalette::Button, spec.button);
    palette.setColor(QPalette::ButtonText, spec.text);
    palette.setColor(QPalette::Highlight, spec.accent);
    palette.setColor(QPalette::HighlightedText, spec.accent.lightness() < 140 ? Qt::white : QColor(12, 14, 18));
    m_preview->setPalette(palette);
    m_preview->setAutoFillBackground(true);
    m_preview->setStyleSheet(NextgenTheme::buildStyleSheet(spec));
}

void NextgenThemeEditorDialog::pickColor(QColor& color, const QString& title)
{
    const QColor picked = QColorDialog::getColor(color, this, title);
    if (picked.isValid()) {
        color = picked;
    }
}

void NextgenThemeEditorDialog::apply()
{
    const auto spec = currentSpec();
    auto* manager = APPLICATION->themeManager();
    QString error;
    if (!NextgenTheme::saveCustomTheme(manager->getApplicationThemesFolder().path(), spec, &error)) {
        QMessageBox::warning(this, tr("Could not save theme"), error);
        return;
    }
    APPLICATION->settings()->set("ApplicationTheme", QString("nextgen-custom"));
    manager->refresh();
    manager->applyCurrentlySelectedTheme();
    emit themeApplied();
}

void NextgenThemeEditorDialog::exportTheme()
{
    const QString path = QFileDialog::getSaveFileName(this, tr("Export theme"), FS::PathCombine(QDir::homePath(), "nextgen-theme.json"),
                                                      tr("Nextgen theme (*.json);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    QJsonObject root = NextgenTheme::buildThemeJson(currentSpec());
    root["format"] = "NEXTGEN-THEME";
    root["styleSheet"] = NextgenTheme::buildStyleSheet(currentSpec());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(QJsonDocument(root).toJson(QJsonDocument::Indented)) < 0) {
        QMessageBox::warning(this, tr("Export failed"), tr("Could not write %1").arg(path));
    }
}

void NextgenThemeEditorDialog::importTheme()
{
    const QString path =
        QFileDialog::getOpenFileName(this, tr("Import theme"), QDir::homePath(), tr("Nextgen theme (*.json);;All files (*)"));
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, tr("Import failed"), tr("Could not read %1").arg(path));
        return;
    }
    const auto root = QJsonDocument::fromJson(file.readAll()).object();
    const auto colors = root.value("colors").toObject();
    if (root.value("format").toString() != "NEXTGEN-THEME" || colors.isEmpty()) {
        QMessageBox::warning(this, tr("Invalid theme"), tr("This is not a Nextgen theme file."));
        return;
    }
    NextgenThemeSpec spec;
    spec.name = root.value("name").toString("Nextgen Custom");
    spec.window = QColor(colors.value("Window").toString());
    spec.base = QColor(colors.value("Base").toString());
    spec.text = QColor(colors.value("Text").toString());
    spec.button = QColor(colors.value("Button").toString());
    spec.accent = QColor(colors.value("Highlight").toString());
    if (!spec.window.isValid() || !spec.base.isValid() || !spec.text.isValid() || !spec.button.isValid() || !spec.accent.isValid()) {
        QMessageBox::warning(this, tr("Invalid theme"), tr("The theme file contains missing or invalid colors."));
        return;
    }
    spec.dark = spec.window.lightness() < 128;
    loadSpec(spec);
}

void NextgenThemeEditorDialog::importSystemPalette()
{
    QPalette palette = QApplication::palette();
    QSettings kdeGlobals(QDir::homePath() + "/.config/kdeglobals", QSettings::IniFormat);
    const QColor accent = kdeGlobals.value("Colors:Selection/BackgroundNormal").value<QColor>();
    if (accent.isValid()) {
        palette.setColor(QPalette::Highlight, accent);
    }
    NextgenThemeSpec spec;
    spec.name = "Desktop";
    spec.dark = palette.color(QPalette::Window).lightness() < 128;
    spec.window = palette.color(QPalette::Window);
    spec.base = palette.color(QPalette::Base);
    spec.text = palette.color(QPalette::WindowText);
    spec.button = palette.color(QPalette::Button);
    spec.accent = palette.color(QPalette::Highlight);
    const auto current = currentSpec();
    spec.fontFamily = current.fontFamily;
    spec.fontSize = current.fontSize;
    spec.cornerRadius = current.cornerRadius;
    spec.density = current.density;
    loadSpec(spec);
}
