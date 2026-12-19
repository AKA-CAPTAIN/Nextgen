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
#include <QHash>
#include <QImage>
#include <QTemporaryDir>
#include <memory>

#include "minecraft/auth/MinecraftAccount.h"
#include "minecraft/skins/SkinModel.h"
#include "ui/dialogs/skins/draw/SkinOpenGLWindow.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QRadioButton;

/// Per-profile skin and cape for an offline account: stores the files through
/// SkinStorage, shows the existing 3D preview, and can optionally write
/// CustomSkinLoader local skin files into the instances using the account.
class OfflineSkinDialog : public QDialog, public SkinProvider {
    Q_OBJECT

   public:
    OfflineSkinDialog(const MinecraftAccountPtr& account, QWidget* parent = nullptr);

    SkinModel* getSelectedSkin() override;
    QHash<QString, QImage> capes() override;

   public slots:
    void accept() override;

   private:
    void chooseSkin();
    void chooseCape();
    void clearSkin();
    void clearCape();
    void exportImage(const QImage& image, const QString& title, const QString& suggestedName);
    void refreshPreview();
    void updateElytra();

    MinecraftAccountPtr m_account;
    QImage m_skinImage;
    QImage m_capeImage;
    bool m_manualModel = false;
    SkinModel::Model m_model = SkinModel::CLASSIC;
    std::unique_ptr<SkinModel> m_previewSkin;
    QTemporaryDir m_previewDir;
    SkinOpenGLWindow* m_preview = nullptr;
    QLabel* m_previewLabel = nullptr;
    QRadioButton* m_classicButton = nullptr;
    QRadioButton* m_slimButton = nullptr;
    QComboBox* m_applyCombo = nullptr;
    QCheckBox* m_elytraCheck = nullptr;
};
