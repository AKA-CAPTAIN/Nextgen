// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "PackUpgradeDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseInstance.h"
#include "meta/Index.h"
#include "meta/Version.h"
#include "meta/VersionList.h"
#include "minecraft/Component.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "modplatform/PackRollback.h"
#include "modplatform/PackUpgradeResolver.h"
#include "modplatform/PackUpgradeTask.h"

namespace {

struct PackInfo {
    QString minecraft;
    QString loader;
};

PackInfo readCurrentPack(const QString& instanceRoot)
{
    PackInfo info;
    QFile pack(QDir(instanceRoot).filePath("mmc-pack.json"));
    if (!pack.open(QIODevice::ReadOnly)) {
        return info;
    }
    const auto doc = QJsonDocument::fromJson(pack.readAll()).object();
    for (const auto& component : doc.value("components").toArray()) {
        const auto obj = component.toObject();
        const QString uid = obj.value("uid").toString();
        if (uid == "net.minecraft") {
            info.minecraft = obj.value("version").toString();
        } else if (uid == "net.fabricmc.fabric-loader") {
            info.loader = "fabric";
        } else if (uid == "org.quiltmc.quilt-loader") {
            info.loader = "quilt";
        } else if (uid == "net.minecraftforge") {
            info.loader = "forge";
        } else if (uid == "net.neoforged") {
            info.loader = "neoforge";
        }
    }
    return info;
}

QString loaderUidFor(const QString& loader)
{
    if (loader == "fabric") {
        return "net.fabricmc.fabric-loader";
    }
    if (loader == "quilt") {
        return "org.quiltmc.quilt-loader";
    }
    if (loader == "forge") {
        return "net.minecraftforge";
    }
    if (loader == "neoforge") {
        return "net.neoforged";
    }
    return {};
}

QString loaderNameFor(const QString& loader)
{
    if (loader == "fabric") {
        return "Fabric";
    }
    if (loader == "quilt") {
        return "Quilt";
    }
    if (loader == "forge") {
        return "Forge";
    }
    if (loader == "neoforge") {
        return "NeoForge";
    }
    return QObject::tr("no loader");
}

QVector<QPair<QString, QString>> captureComponents(PackProfile* profile)
{
    QVector<QPair<QString, QString>> out;
    for (int i = 0; i < profile->rowCount(); ++i) {
        auto component = profile->getComponent(static_cast<size_t>(i));
        if (component) {
            out.append({ component->getID(), component->getVersion() });
        }
    }
    return out;
}

void revertComponents(PackProfile* profile, const QVector<QPair<QString, QString>>& previous)
{
    QStringList previousUids;
    for (const auto& entry : previous) {
        previousUids << entry.first;
    }
    for (int i = profile->rowCount() - 1; i >= 0; --i) {
        auto component = profile->getComponent(static_cast<size_t>(i));
        if (component && !previousUids.contains(component->getID())) {
            profile->remove(i);
        }
    }
    for (const auto& entry : previous) {
        profile->setComponentVersion(entry.first, entry.second, false);
    }
    profile->saveNow();
}

bool waitForProfile(PackProfile* profile, QString& error)
{
    auto task = profile->getCurrentTask();
    if (!task) {
        return true;
    }
    if (task->isRunning()) {
        QEventLoop loop;
        QObject::connect(task.get(), &Task::finished, &loop, &QEventLoop::quit);
        loop.exec();
    }
    if (task->getState() != Task::State::Succeeded) {
        error = task->failReason().isEmpty() ? QObject::tr("Could not resolve the components for the new version.") : task->failReason();
        return false;
    }
    return true;
}

bool applyTargetVersion(MinecraftInstance* instance, const PackTarget& target, QString& error)
{
    auto* profile = instance->getPackProfile();
    if (!profile) {
        error = QObject::tr("This instance has no component profile.");
        return false;
    }

    const QString desiredUid = loaderUidFor(target.loader);
    for (const QString& uid : Component::KNOWN_MODLOADERS.keys()) {
        if (uid == desiredUid) {
            continue;
        }
        if (profile->getComponent(uid) && !profile->remove(uid)) {
            error = QObject::tr("Could not remove the old mod loader component.");
            return false;
        }
    }

    if (!desiredUid.isEmpty()) {
        auto versions = APPLICATION->metadataIndex()->get(desiredUid);
        versions->waitToLoad();
        auto version = versions->getRecommendedForParent("net.minecraft", target.minecraft);
        if (!version) {
            version = versions->getLatestForParent("net.minecraft", target.minecraft);
        }
        if (!version) {
            error = QObject::tr("No %1 build is available for Minecraft %2.").arg(loaderNameFor(target.loader), target.minecraft);
            return false;
        }
        profile->setComponentVersion(desiredUid, version->version(), false);
    }

    // Marking the game version as important makes the profile resolve the
    // loader and the other linked components to builds for the new version.
    profile->setComponentVersion("net.minecraft", target.minecraft, true);
    if (!waitForProfile(profile, error)) {
        return false;
    }
    profile->saveNow();
    return true;
}

}  // namespace

PackUpgradeDialog::PackUpgradeDialog(BaseInstance* instance, QWidget* parent) : QDialog(parent), m_instance(instance)
{
    setWindowTitle(tr("Upgrade or downgrade - %1").arg(instance->name()));
    resize(720, 520);

    const PackInfo current = readCurrentPack(instance->instanceRoot());

    auto* layout = new QVBoxLayout(this);
    auto* intro = new QLabel(tr("Current: Minecraft %1, %2. Pick the version the pack should move to; "
                                "mods are then looked up for that version and loader.")
                                 .arg(current.minecraft.isEmpty() ? tr("unknown") : current.minecraft, loaderNameFor(current.loader)),
                             this);
    intro->setWordWrap(true);
    layout->addWidget(intro);

    auto* form = new QFormLayout();
    m_versionCombo = new QComboBox(this);
    m_versionCombo->setEditable(true);
    if (!current.minecraft.isEmpty()) {
        m_versionCombo->addItem(current.minecraft);
        m_versionCombo->setCurrentText(current.minecraft);
    }
    m_loaderCombo = new QComboBox(this);
    m_loaderCombo->addItem(tr("Fabric"), "fabric");
    m_loaderCombo->addItem(tr("Quilt"), "quilt");
    m_loaderCombo->addItem(tr("Forge"), "forge");
    m_loaderCombo->addItem(tr("NeoForge"), "neoforge");
    m_loaderCombo->addItem(tr("No loader"), "");
    const int loaderIndex = m_loaderCombo->findData(current.loader);
    m_loaderCombo->setCurrentIndex(loaderIndex >= 0 ? loaderIndex : m_loaderCombo->count() - 1);
    form->addRow(tr("Minecraft version"), m_versionCombo);
    form->addRow(tr("Mod loader"), m_loaderCombo);
    layout->addLayout(form);

    auto* planRow = new QHBoxLayout();
    m_planButton = new QPushButton(tr("Build plan"), this);
    connect(m_planButton, &QPushButton::clicked, this, &PackUpgradeDialog::buildPlan);
    planRow->addWidget(m_planButton);
    planRow->addStretch();
    layout->addLayout(planRow);

    m_status = new QLabel(tr("Pick a target and build the plan to see what will happen."), this);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);

    m_table = new QTableWidget(this);
    m_table->setColumnCount(4);
    m_table->setHorizontalHeaderLabels({ tr("Mod"), tr("Installed"), tr("Target"), tr("Action") });
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(m_table, 1);

    auto* note = new QLabel(tr("A rollback snapshot of the mods, configs and version is taken before anything is changed."), this);
    note->setWordWrap(true);
    layout->addWidget(note);

    auto* buttons = new QHBoxLayout();
    m_restoreButton = new QPushButton(tr("Restore previous state"), this);
    m_restoreButton->setVisible(false);
    connect(m_restoreButton, &QPushButton::clicked, this, &PackUpgradeDialog::restorePreviousState);
    buttons->addWidget(m_restoreButton);
    buttons->addStretch();
    m_applyButton = new QPushButton(tr("Apply changes"), this);
    m_applyButton->setEnabled(false);
    connect(m_applyButton, &QPushButton::clicked, this, &PackUpgradeDialog::applyPlan);
    buttons->addWidget(m_applyButton);
    auto* closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    buttons->addWidget(closeButtons);
    layout->addLayout(buttons);

    const auto versionList = APPLICATION->metadataIndex()->get("net.minecraft");
    if (versionList->isLoaded()) {
        populateMinecraftVersions();
    } else {
        auto task = versionList->getLoadTask();
        connect(task.get(), &Task::finished, this, [this] { populateMinecraftVersions(); });
        task->start();
    }
}

void PackUpgradeDialog::populateMinecraftVersions()
{
    const auto versionList = APPLICATION->metadataIndex()->get("net.minecraft");
    if (!versionList->isLoaded()) {
        // Offline and uncached: the editable combo still accepts a version.
        return;
    }
    QStringList releases;
    QStringList others;
    for (const auto& version : versionList->versions()) {
        if (version->type() == "release") {
            releases << version->version();
        } else {
            others << version->version();
        }
    }
    const QStringList versions = releases.isEmpty() ? others : releases;
    const QString current = m_versionCombo->currentText();
    for (const QString& version : versions) {
        if (m_versionCombo->findText(version) < 0) {
            m_versionCombo->addItem(version);
        }
    }
    m_versionCombo->setCurrentText(current);
}

void PackUpgradeDialog::buildPlan()
{
    const QString version = m_versionCombo->currentText().trimmed();
    if (version.isEmpty()) {
        QMessageBox::warning(this, tr("Missing target"), tr("Enter the Minecraft version to upgrade to."));
        return;
    }
    const PackTarget target{ version, m_loaderCombo->currentData().toString() };
    const QString modsDir = QDir(m_instance->gameRoot()).filePath("mods");
    if (!QDir(modsDir).exists()) {
        m_status->setText(tr("This instance has no mods folder, so there is nothing to resolve."));
        m_plan.clear();
        m_missingResolved = false;
        fillTable();
        updateApplyButton();
        return;
    }
    const auto mods = PackUpgradeResolver::scanMods(modsDir);
    if (mods.isEmpty()) {
        m_status->setText(tr("No mods were found in this instance."));
        m_plan.clear();
        m_missingResolved = false;
        fillTable();
        updateApplyButton();
        return;
    }

    if (m_resolver) {
        m_resolver->abort();
        m_resolver->deleteLater();
        m_resolver = nullptr;
    }
    m_plan.clear();
    m_missingResolved = false;
    fillTable();
    setBusy(true);
    m_status->setText(
        tr("Resolving %n mod(s) for Minecraft %1 (%2)...", nullptr, mods.size()).arg(target.minecraft, loaderNameFor(target.loader)));

    auto* resolver = new PackUpgradeResolverTask(mods, modsDir, target, this);
    m_resolver = resolver;
    connect(resolver, &Task::status, m_status, &QLabel::setText);
    connect(resolver, &Task::succeeded, this, [this, resolver] {
        if (m_resolver != resolver) {
            return;
        }
        resolverFinished();
    });
    connect(resolver, &Task::failed, this, [this, resolver](const QString& reason) {
        if (m_resolver != resolver) {
            return;
        }
        m_resolver->deleteLater();
        m_resolver = nullptr;
        setBusy(false);
        m_status->setText(tr("Could not resolve the mods: %1").arg(reason));
        QMessageBox::warning(this, tr("Resolution failed"),
                             tr("The mod versions could not be looked up: %1\n\nNothing was changed.").arg(reason));
    });
    resolver->start();
}

void PackUpgradeDialog::resolverFinished()
{
    m_plan = m_resolver->plan();
    m_resolver->deleteLater();
    m_resolver = nullptr;
    setBusy(false);
    fillTable();

    const auto counts = PackUpgradePlanner::summarize(m_plan);
    m_status->setText(tr("%1 changed, %2 unchanged, %3 missing.")
                          .arg(counts.value("change", 0))
                          .arg(counts.value("keep", 0))
                          .arg(counts.value("missing", 0)));
    promptForMissingMods();
}

void PackUpgradeDialog::promptForMissingMods()
{
    int missing = 0;
    QStringList names;
    for (const auto& item : m_plan) {
        if (item.action == PackPlanItem::Action::Missing) {
            ++missing;
            names << item.mod.name;
        }
    }
    if (missing == 0) {
        m_missingResolved = true;
        updateApplyButton();
        return;
    }

    QMessageBox box(this);
    box.setIcon(QMessageBox::Question);
    box.setWindowTitle(tr("Missing mods"));
    box.setText(tr("%n mod(s) have no version for the target.", nullptr, missing));
    box.setInformativeText(tr("Missing: %1\n\nWhat should happen to them?").arg(names.join(", ")));
    auto* removeButton = box.addButton(tr("Continue without them"), QMessageBox::AcceptRole);
    auto* disableButton = box.addButton(tr("Keep old version disabled"), QMessageBox::ActionRole);
    box.addButton(QMessageBox::Cancel);
    box.setDefaultButton(disableButton);
    box.exec();

    if (box.clickedButton() == removeButton) {
        m_missingPolicy = PackUpgradeApply::MissingPolicy::RemoveOld;
        m_missingResolved = true;
    } else if (box.clickedButton() == disableButton) {
        m_missingPolicy = PackUpgradeApply::MissingPolicy::DisableOld;
        m_missingResolved = true;
    } else {
        m_missingResolved = false;
        m_status->setText(tr("Cancelled: %n mod(s) have no version for the target.", nullptr, missing));
    }
    fillTable();
    updateApplyButton();
}

void PackUpgradeDialog::fillTable()
{
    m_table->setRowCount(m_plan.size());
    for (int i = 0; i < m_plan.size(); ++i) {
        const auto& item = m_plan[i];
        QString action;
        QString targetVersion;
        switch (item.action) {
            case PackPlanItem::Action::Keep:
                action = tr("Unchanged");
                targetVersion = item.mod.version;
                break;
            case PackPlanItem::Action::Change:
                action = tr("Changed");
                targetVersion = item.newVersion;
                break;
            case PackPlanItem::Action::Disable:
                action = tr("Disabled");
                targetVersion = tr("old version, disabled");
                break;
            case PackPlanItem::Action::Missing:
                if (m_missingResolved) {
                    action = m_missingPolicy == PackUpgradeApply::MissingPolicy::RemoveOld ? tr("Removed") : tr("Kept disabled");
                } else {
                    action = tr("Missing");
                }
                targetVersion = tr("none");
                break;
        }
        auto* nameItem = new QTableWidgetItem(item.mod.name);
        nameItem->setToolTip(item.mod.file);
        m_table->setItem(i, 0, nameItem);
        m_table->setItem(i, 1, new QTableWidgetItem(item.mod.version));
        m_table->setItem(i, 2, new QTableWidgetItem(targetVersion));
        m_table->setItem(i, 3, new QTableWidgetItem(action));
    }
}

void PackUpgradeDialog::updateApplyButton()
{
    bool actionable = false;
    for (const auto& item : m_plan) {
        if (item.action != PackPlanItem::Action::Keep) {
            actionable = true;
            break;
        }
    }
    m_applyButton->setEnabled(actionable && m_missingResolved && !m_busy);
}

void PackUpgradeDialog::setBusy(bool busy)
{
    m_busy = busy;
    m_versionCombo->setEnabled(!busy);
    m_loaderCombo->setEnabled(!busy);
    m_planButton->setEnabled(!busy);
    m_restoreButton->setEnabled(!busy);
    if (busy) {
        m_applyButton->setEnabled(false);
    } else {
        updateApplyButton();
    }
}

void PackUpgradeDialog::applyPlan()
{
    if (m_plan.isEmpty() || !m_missingResolved) {
        return;
    }
    const PackTarget target{ m_versionCombo->currentText().trimmed(), m_loaderCombo->currentData().toString() };
    const QString modsDir = QDir(m_instance->gameRoot()).filePath("mods");
    setBusy(true);
    m_status->setText(tr("Preparing the upgrade..."));

    auto* task = new PackUpgradeTask(m_instance->instanceRoot(), modsDir, m_plan, m_missingPolicy, this);
    connect(task, &Task::status, m_status, &QLabel::setText);
    connect(task, &Task::failed, this, [this, task](const QString& reason) {
        const auto result = task->result();
        task->deleteLater();
        setBusy(false);
        if (result.rolledBack) {
            m_status->setText(tr("The upgrade failed and the previous state was restored."));
            QMessageBox::warning(this, tr("Upgrade failed"), tr("%1\n\nAll changes were rolled back.").arg(reason));
        } else {
            m_status->setText(tr("The upgrade failed: %1").arg(reason));
            QMessageBox::warning(this, tr("Upgrade failed"), tr("%1\n\nNothing was changed.").arg(reason));
        }
    });
    connect(task, &Task::succeeded, this, [this, task, target] {
        const auto result = task->result();
        task->deleteLater();
        m_snapshotDir = result.snapshotDir;

        const PackInfo before = readCurrentPack(m_instance->instanceRoot());
        if (auto* minecraft = dynamic_cast<MinecraftInstance*>(m_instance);
            minecraft && (before.minecraft != target.minecraft || before.loader != target.loader)) {
            m_status->setText(tr("Switching the instance to Minecraft %1 (%2)...").arg(target.minecraft, loaderNameFor(target.loader)));
            m_previousComponents = captureComponents(minecraft->getPackProfile());
            QString error;
            if (!applyTargetVersion(minecraft, target, error)) {
                revertComponents(minecraft->getPackProfile(), m_previousComponents);
                PackRollback::restoreSnapshot(m_instance->instanceRoot(), m_snapshotDir);
                m_previousComponents.clear();
                m_missingResolved = false;
                setBusy(false);
                m_status->setText(tr("The upgrade failed and the previous state was restored."));
                QMessageBox::warning(this, tr("Upgrade failed"), tr("%1\n\nAll changes were rolled back.").arg(error));
                return;
            }
        }

        m_missingResolved = false;
        setBusy(false);
        m_restoreButton->setVisible(!m_snapshotDir.isEmpty());
        m_status->setText(tr("Done. The instance now targets Minecraft %1 (%2).").arg(target.minecraft, loaderNameFor(target.loader)));
        QMessageBox::information(this, tr("Upgrade finished"),
                                 tr("The mods and the instance version were updated.\n\nIf the game does not start, use "
                                    "\"Restore previous state\" to go back."));
    });
    task->start();
}

void PackUpgradeDialog::restorePreviousState()
{
    if (m_snapshotDir.isEmpty()) {
        return;
    }
    const auto answer = QMessageBox::question(this, tr("Restore previous state"),
                                              tr("Restore the mods, configs and game version from before the upgrade?"));
    if (answer != QMessageBox::Yes) {
        return;
    }
    setBusy(true);
    if (auto* minecraft = dynamic_cast<MinecraftInstance*>(m_instance); minecraft && !m_previousComponents.isEmpty()) {
        revertComponents(minecraft->getPackProfile(), m_previousComponents);
    }
    const int restored = PackRollback::restoreSnapshot(m_instance->instanceRoot(), m_snapshotDir);
    setBusy(false);
    if (restored < 0) {
        QMessageBox::warning(this, tr("Restore failed"), tr("The rollback snapshot could not be read."));
        return;
    }
    m_restoreButton->setVisible(false);
    m_snapshotDir.clear();
    m_previousComponents.clear();
    m_status->setText(tr("The previous state was restored (%1 file(s)).").arg(restored));
}
