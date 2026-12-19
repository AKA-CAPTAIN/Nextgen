// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "HealthDialog.h"

#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseInstance.h"
#include "health/InstanceHealth.h"
#include "health/InstanceHealthFix.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/InstanceWindow.h"
#include "ui/pages/BasePage.h"
#include "ui/widgets/MinecraftSettingsWidget.h"

HealthDialog::HealthDialog(BaseInstance* instance, QWidget* parent) : QDialog(parent), m_instance(instance)
{
    setWindowTitle(tr("Health check - %1").arg(instance->name()));
    resize(640, 480);

    auto* layout = new QVBoxLayout(this);
    m_summary = new QLabel(this);
    m_summary->setWordWrap(true);
    layout->addWidget(m_summary);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto* container = new QWidget(scroll);
    m_findingsLayout = new QVBoxLayout(container);
    m_findingsLayout->setAlignment(Qt::AlignTop);
    scroll->setWidget(container);
    layout->addWidget(scroll);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    layout->addWidget(buttons);

    refresh();
}

void HealthDialog::refresh()
{
    // clear the old list
    while (QLayoutItem* item = m_findingsLayout->takeAt(0)) {
        if (auto* widget = item->widget()) {
            widget->deleteLater();
        }
        delete item;
    }

    const auto findings = InstanceHealth::checkInstance(m_instance->instanceRoot());
    m_summary->setText(findings.isEmpty()
                           ? tr("Everything looks fine.")
                           : tr("%1 finding(s). Fixes are one click and can be undone by re-enabling the file.").arg(findings.size()));

    for (const auto& finding : findings) {
        auto* box = new QFrame(this);
        box->setFrameShape(QFrame::StyledPanel);
        auto* boxLayout = new QVBoxLayout(box);
        const QString level = finding.level == HealthFinding::Level::Critical  ? "CRIT"
                              : finding.level == HealthFinding::Level::Warning ? "WARN"
                                                                               : "INFO";
        auto* title = new QLabel(QString("<b>[%1] %2</b>").arg(level, finding.title.toHtmlEscaped()), box);
        title->setWordWrap(true);
        auto* detail = new QLabel(finding.detail, box);
        detail->setWordWrap(true);
        boxLayout->addWidget(title);
        boxLayout->addWidget(detail);

        if (finding.action == "java" || finding.action == "memory") {
            auto* row = new QHBoxLayout();
            auto* open = new QPushButton(finding.action == "java" ? tr("Open Java settings") : tr("Open memory settings"), box);
            connect(open, &QPushButton::clicked, this, [this] { openSettings("javaPage"); });
            row->addWidget(open);
            row->addStretch();
            boxLayout->addLayout(row);
        }

        const bool enableAction = finding.action == "enable-mods";
        for (const QString& file : finding.fixableFiles) {
            auto* row = new QHBoxLayout();
            auto* button = new QPushButton(
                enableAction ? tr("Enable %1").arg(file.chopped(QString(".disabled").size())) : tr("Disable %1").arg(file), box);
            connect(button, &QPushButton::clicked, this, [this, file, enableAction] {
                if (enableAction) {
                    InstanceHealthFix::enableModFile(m_instance->instanceRoot(), file);
                } else {
                    InstanceHealthFix::disableModFile(m_instance->instanceRoot(), file);
                }
                refresh();
            });
            row->addWidget(button);
            row->addStretch();
            boxLayout->addLayout(row);
        }
        m_findingsLayout->addWidget(box);
    }
}

void HealthDialog::openSettings(const QString& tab)
{
    auto* instance = dynamic_cast<MinecraftInstance*>(m_instance);
    if (!instance) {
        return;
    }
    auto* window = APPLICATION->showInstanceWindow(instance, "settings");
    if (window) {
        if (auto* settings = dynamic_cast<MinecraftSettingsWidget*>(window->selectedPage())) {
            settings->selectTab(tab);
        }
    }
    accept();
}
