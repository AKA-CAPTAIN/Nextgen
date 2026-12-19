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

#include "BaseInstance.h"
#include "health/InstanceHealth.h"
#include "health/InstanceHealthFix.h"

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
    m_summary->setText(findings.isEmpty() ? tr("Everything looks fine.")
                                          : tr("%1 finding(s). Fixes are one click and can be undone by re-enabling the file.")
                                                .arg(findings.size()));

    for (const auto& finding : findings) {
        auto* box = new QFrame(this);
        box->setFrameShape(QFrame::StyledPanel);
        auto* boxLayout = new QVBoxLayout(box);
        const QString level = finding.level == HealthFinding::Level::Critical ? "CRIT"
                              : finding.level == HealthFinding::Level::Warning ? "WARN"
                                                                               : "INFO";
        auto* title = new QLabel(QString("<b>[%1] %2</b>").arg(level, finding.title.toHtmlEscaped()), box);
        title->setWordWrap(true);
        auto* detail = new QLabel(finding.detail, box);
        detail->setWordWrap(true);
        boxLayout->addWidget(title);
        boxLayout->addWidget(detail);

        for (const QString& file : finding.fixableFiles) {
            auto* row = new QHBoxLayout();
            auto* disable = new QPushButton(tr("Disable %1").arg(file), box);
            connect(disable, &QPushButton::clicked, this, [this, file] {
                const QString disabled = InstanceHealthFix::disableModFile(m_instance->instanceRoot(), file);
                if (!disabled.isEmpty()) {
                    refresh();
                }
            });
            row->addWidget(disable);
            row->addStretch();
            boxLayout->addLayout(row);
        }
        m_findingsLayout->addWidget(box);
    }
}
