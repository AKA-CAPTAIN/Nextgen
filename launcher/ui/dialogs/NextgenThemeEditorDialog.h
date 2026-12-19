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

#include <QDialog>

#include "ui/themes/NextgenTheme.h"

class QCheckBox;
class QComboBox;
class QFontComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QPushButton;
class QSlider;
class QSpinBox;

/// Visual editor for a Nextgen palette theme with a live sample and file
/// export/import in the same JSON format the custom theme loader reads.
class NextgenThemeEditorDialog : public QDialog {
    Q_OBJECT

   public:
    explicit NextgenThemeEditorDialog(QWidget* parent = nullptr);

   signals:
    void themeApplied();

   private:
    void buildUi();
    void loadSpec(const NextgenThemeSpec& spec);
    NextgenThemeSpec currentSpec() const;
    void updatePreview();
    void pickColor(QColor& color, const QString& title);
    void apply();
    void exportTheme();
    void importTheme();
    void importSystemPalette();

    QLineEdit* m_name;
    QCheckBox* m_dark;
    QPushButton* m_windowColor;
    QPushButton* m_baseColor;
    QPushButton* m_textColor;
    QPushButton* m_buttonColor;
    QPushButton* m_accentColor;
    QFontComboBox* m_font;
    QSpinBox* m_fontSize;
    QSlider* m_radius;
    QLabel* m_radiusValue;
    QComboBox* m_density;
    QFrame* m_preview;
};
