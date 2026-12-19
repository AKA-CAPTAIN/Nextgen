// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "OfflineSkinDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/auth/AccountList.h"
#include "settings/SettingsObject.h"
#include "skins/OfflineSkinApply.h"
#include "skins/SkinStorage.h"

namespace {

QString offlineSkinsDir()
{
    return QDir(APPLICATION->dataRoot()).filePath("offline-skins");
}

QString modePath(const QString& profileId)
{
    return QDir(offlineSkinsDir()).filePath(profileId + ".mode");
}

QString readMode(const QString& profileId)
{
    QFile file(modePath(profileId));
    if (!file.open(QIODevice::ReadOnly)) {
        return "none";
    }
    const QString mode = QString::fromUtf8(file.readAll()).trimmed();
    return mode == "csl" ? "csl" : "none";
}

void writeMode(const QString& profileId, const QString& mode)
{
    QDir().mkpath(offlineSkinsDir());
    QFile file(modePath(profileId));
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(mode.toUtf8());
    }
}

}  // namespace

OfflineSkinDialog::OfflineSkinDialog(const MinecraftAccountPtr& account, QWidget* parent) : QDialog(parent), m_account(account)
{
    setWindowTitle(tr("Skin and cape - %1").arg(account->profileName()));
    resize(720, 520);

    const QString dir = offlineSkinsDir();
    m_skinImage = SkinStorage::loadSkin(dir, account->profileId());
    m_capeImage = SkinStorage::loadCape(dir, account->profileId());
    if (!m_skinImage.isNull()) {
        const auto info = SkinStorage::inspectSkin(m_skinImage);
        m_model = info.slim ? SkinModel::SLIM : SkinModel::CLASSIC;
    }

    auto* layout = new QVBoxLayout(this);
    auto* header = new QLabel(QString("<b>%1</b><br>%2").arg(account->profileName().toHtmlEscaped(), account->profileId()), this);
    header->setWordWrap(true);
    layout->addWidget(header);

    auto* body = new QHBoxLayout();
    if (SkinOpenGLWindow::hasOpenGL()) {
        m_preview = new SkinOpenGLWindow(this, palette().color(QPalette::Normal, QPalette::Base));
        body->addWidget(QWidget::createWindowContainer(m_preview, this), 1);
    } else {
        m_previewLabel = new QLabel(this);
        m_previewLabel->setMinimumSize(220, 300);
        m_previewLabel->setAlignment(Qt::AlignCenter);
        body->addWidget(m_previewLabel, 1);
    }

    auto* controls = new QVBoxLayout();
    auto* buttonsRow = new QHBoxLayout();
    auto* chooseSkinButton = new QPushButton(tr("Choose skin PNG..."), this);
    chooseSkinButton->setObjectName("chooseSkinButton");
    connect(chooseSkinButton, &QPushButton::clicked, this, &OfflineSkinDialog::chooseSkin);
    buttonsRow->addWidget(chooseSkinButton);
    auto* clearSkinButton = new QPushButton(tr("Remove skin"), this);
    clearSkinButton->setObjectName("removeSkinButton");
    connect(clearSkinButton, &QPushButton::clicked, this, &OfflineSkinDialog::clearSkin);
    buttonsRow->addWidget(clearSkinButton);
    controls->addLayout(buttonsRow);

    auto* capeRow = new QHBoxLayout();
    auto* chooseCapeButton = new QPushButton(tr("Choose cape PNG..."), this);
    chooseCapeButton->setObjectName("chooseCapeButton");
    connect(chooseCapeButton, &QPushButton::clicked, this, &OfflineSkinDialog::chooseCape);
    capeRow->addWidget(chooseCapeButton);
    auto* clearCapeButton = new QPushButton(tr("Remove cape"), this);
    clearCapeButton->setObjectName("removeCapeButton");
    connect(clearCapeButton, &QPushButton::clicked, this, &OfflineSkinDialog::clearCape);
    capeRow->addWidget(clearCapeButton);
    controls->addLayout(capeRow);

    auto* exportRow = new QHBoxLayout();
    auto* exportSkinButton = new QPushButton(tr("Export skin..."), this);
    exportSkinButton->setObjectName("exportSkinButton");
    connect(exportSkinButton, &QPushButton::clicked, this,
            [this] { exportImage(m_skinImage, tr("Export skin"), m_account->profileName() + ".png"); });
    exportRow->addWidget(exportSkinButton);
    auto* exportCapeButton = new QPushButton(tr("Export cape..."), this);
    exportCapeButton->setObjectName("exportCapeButton");
    connect(exportCapeButton, &QPushButton::clicked, this,
            [this] { exportImage(m_capeImage, tr("Export cape"), m_account->profileName() + "-cape.png"); });
    exportRow->addWidget(exportCapeButton);
    controls->addLayout(exportRow);

    auto* modelLabel = new QLabel(tr("Arm style"), this);
    controls->addWidget(modelLabel);
    m_classicButton = new QRadioButton(tr("Classic (Steve)"), this);
    m_slimButton = new QRadioButton(tr("Slim (Alex)"), this);
    m_classicButton->setChecked(m_model == SkinModel::CLASSIC);
    m_slimButton->setChecked(m_model == SkinModel::SLIM);
    connect(m_classicButton, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            m_model = SkinModel::CLASSIC;
            m_manualModel = true;
            refreshPreview();
        }
    });
    connect(m_slimButton, &QRadioButton::toggled, this, [this](bool checked) {
        if (checked) {
            m_model = SkinModel::SLIM;
            m_manualModel = true;
            refreshPreview();
        }
    });
    controls->addWidget(m_classicButton);
    controls->addWidget(m_slimButton);

    m_elytraCheck = new QCheckBox(tr("Show as elytra"), this);
    connect(m_elytraCheck, &QCheckBox::toggled, this, &OfflineSkinDialog::updateElytra);
    controls->addWidget(m_elytraCheck);

    auto* applyLabel = new QLabel(tr("Use in game"), this);
    controls->addWidget(applyLabel);
    m_applyCombo = new QComboBox(this);
    m_applyCombo->addItem(tr("Launcher preview only"), "none");
    m_applyCombo->addItem(tr("CustomSkinLoader local skin (needs the mod installed)"), "csl");
    m_applyCombo->setCurrentIndex(m_applyCombo->findData(readMode(account->profileId())));
    controls->addWidget(m_applyCombo);

    auto* note = new QLabel(tr("CustomSkinLoader writes the skin into each instance that uses this account "
                               "and puts LocalSkin first in its config. Nothing is changed in game unless you pick it."),
                            this);
    note->setWordWrap(true);
    controls->addWidget(note);
    controls->addStretch();
    body->addLayout(controls, 1);
    layout->addLayout(body, 1);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &OfflineSkinDialog::accept);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(buttonBox);

    updateElytra();
    refreshPreview();
}

void OfflineSkinDialog::chooseSkin()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Select skin PNG"), QString(), tr("PNG images (*.png)"));
    if (path.isEmpty()) {
        return;
    }
    QImage image(path);
    const auto info = SkinStorage::inspectSkin(image);
    if (!info.valid) {
        QMessageBox::warning(this, tr("Invalid skin"), tr("The image must be 64x64, 64x32 or a larger multiple of those sizes."));
        return;
    }
    m_skinImage = image;
    if (!m_manualModel) {
        m_model = info.slim ? SkinModel::SLIM : SkinModel::CLASSIC;
        m_classicButton->setChecked(m_model == SkinModel::CLASSIC);
        m_slimButton->setChecked(m_model == SkinModel::SLIM);
    }
    refreshPreview();
}

void OfflineSkinDialog::chooseCape()
{
    const QString path = QFileDialog::getOpenFileName(this, tr("Select cape PNG"), QString(), tr("PNG images (*.png)"));
    if (path.isEmpty()) {
        return;
    }
    QImage image(path);
    if (!SkinStorage::isValidCape(image)) {
        QMessageBox::warning(this, tr("Invalid cape"), tr("A cape image must be 64x32 or a larger multiple."));
        return;
    }
    m_capeImage = image;
    refreshPreview();
}

void OfflineSkinDialog::clearSkin()
{
    m_skinImage = QImage();
    refreshPreview();
}

void OfflineSkinDialog::clearCape()
{
    m_capeImage = QImage();
    refreshPreview();
}

void OfflineSkinDialog::exportImage(const QImage& image, const QString& title, const QString& suggestedName)
{
    if (image.isNull()) {
        QMessageBox::information(this, title, tr("There is nothing to export."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, title, suggestedName, tr("PNG images (*.png)"));
    if (path.isEmpty()) {
        return;
    }
    if (!image.save(path, "PNG")) {
        QMessageBox::warning(this, title, tr("Could not save %1").arg(path));
    }
}

void OfflineSkinDialog::refreshPreview()
{
    if (m_skinImage.isNull()) {
        m_previewSkin.reset();
    } else {
        if (!m_previewDir.isValid()) {
            m_previewDir.setAutoRemove(true);
        }
        const QString path = m_previewDir.filePath("preview.png");
        QFile::remove(path);
        if (m_skinImage.save(path, "PNG")) {
            m_previewSkin = std::make_unique<SkinModel>(path);
            m_previewSkin->setModel(m_model);
            m_previewSkin->setCapeId(m_capeImage.isNull() ? QString() : QStringLiteral("local"));
        }
    }
    if (m_preview) {
        m_preview->setElytraVisible(m_elytraCheck->isChecked());
        if (m_previewSkin) {
            m_preview->updateScene(m_previewSkin.get());
        }
        m_preview->updateCape(m_capeImage);
    } else if (m_previewLabel) {
        if (m_previewSkin) {
            m_previewLabel->setPixmap(QPixmap::fromImage(m_previewSkin->getPreview())
                                          .scaled(m_previewLabel->size(), Qt::KeepAspectRatio, Qt::FastTransformation));
        } else {
            m_previewLabel->clear();
            m_previewLabel->setText(tr("No skin chosen"));
        }
    }
}

void OfflineSkinDialog::updateElytra()
{
    refreshPreview();
}

SkinModel* OfflineSkinDialog::getSelectedSkin()
{
    return m_previewSkin.get();
}

QHash<QString, QImage> OfflineSkinDialog::capes()
{
    QHash<QString, QImage> out;
    if (!m_capeImage.isNull()) {
        out["local"] = m_capeImage;
    }
    return out;
}

void OfflineSkinDialog::accept()
{
    const QString profileId = m_account->profileId();
    const QString dir = offlineSkinsDir();
    if (m_skinImage.isNull()) {
        QFile::remove(QDir(dir).filePath(profileId + ".png"));
    } else if (!SkinStorage::saveSkin(dir, profileId, m_skinImage)) {
        QMessageBox::warning(this, tr("Skin not saved"), tr("Could not write the skin file."));
        return;
    }
    if (m_capeImage.isNull()) {
        QFile::remove(QDir(dir).filePath(profileId + "-cape.png"));
    } else if (!SkinStorage::saveCape(dir, profileId, m_capeImage)) {
        QMessageBox::warning(this, tr("Cape not saved"), tr("Could not write the cape file."));
        return;
    }

    const QString mode = m_applyCombo->currentData().toString();
    auto* instances = APPLICATION->instances();
    auto* accounts = APPLICATION->accounts();
    const auto defaultAccount = accounts->defaultAccount();
    const bool isDefault = defaultAccount && defaultAccount->profileId() == profileId;
    QStringList errors;
    for (int i = 0; instances && i < instances->count(); ++i) {
        auto* instance = instances->at(i);
        const QString instanceAccount = instance->settings()->get("InstanceAccountId").toString();
        const bool usesAccount = instanceAccount.isEmpty() ? isDefault : instanceAccount == profileId;
        if (!usesAccount || instance->gameRoot().isEmpty()) {
            continue;
        }
        QString error;
        const bool ok = mode == "csl" ? OfflineSkinApply::writeCustomSkinLoader(instance->gameRoot(), m_account->profileName(), m_skinImage,
                                                                                m_capeImage, &error)
                                      : OfflineSkinApply::clearCustomSkinLoader(instance->gameRoot(), m_account->profileName(), &error);
        if (!ok && !error.isEmpty()) {
            errors.append(error);
        }
    }
    if (!errors.isEmpty()) {
        QMessageBox::warning(this, tr("Skin not applied in game"), errors.join('\n'));
        return;
    }
    writeMode(profileId, mode);
    accept();
}
