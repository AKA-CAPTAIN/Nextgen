// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 */

#include <QTest>

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include "ui/themes/NextgenTheme.h"

class NextgenThemeTest : public QObject {
    Q_OBJECT
   private slots:
    void defaultSpecMatchesPalette()
    {
        const auto dark = NextgenTheme::defaultSpec(true, QColor("#22d3ee"));
        QVERIFY(dark.dark);
        QCOMPARE(dark.window, NextgenTheme::makePalette(true, QColor("#22d3ee")).color(QPalette::Window));
        QCOMPARE(dark.accent, QColor("#22d3ee"));

        const auto light = NextgenTheme::defaultSpec(false, QColor("#fb7185"));
        QVERIFY(!light.dark);
        QVERIFY(light.window.lightness() > light.text.lightness());
    }

    void saveCustomThemeWritesLoadableFiles()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        NextgenThemeSpec spec = NextgenTheme::defaultSpec(true, QColor("#34d399"));
        spec.name = "My Theme";
        spec.fontFamily = "DejaVu Sans";
        spec.fontSize = 12;
        spec.cornerRadius = 10;
        spec.density = 2;

        QString error;
        QVERIFY(NextgenTheme::saveCustomTheme(dir.path(), spec, &error));
        QVERIFY(error.isEmpty());

        const QString themeDir = QDir(dir.path()).filePath("nextgen-custom");
        QFile jsonFile(QDir(themeDir).filePath("theme.json"));
        QVERIFY(jsonFile.open(QIODevice::ReadOnly));
        const auto root = QJsonDocument::fromJson(jsonFile.readAll()).object();
        QCOMPARE(root.value("name").toString(), QString("My Theme"));
        QCOMPARE(root.value("widgets").toString(), QString("Fusion"));
        QCOMPARE(root.value("qssFilePath").toString(), QString("themeStyle.css"));
        const auto colors = root.value("colors").toObject();
        QCOMPARE(colors.value("Highlight").toString(), QString("#34d399"));
        QCOMPARE(colors.value("Window").toString(), spec.window.name());

        QFile qssFile(QDir(themeDir).filePath("themeStyle.css"));
        QVERIFY(qssFile.open(QIODevice::ReadOnly));
        const QString qss = QString::fromUtf8(qssFile.readAll());
        QVERIFY(qss.contains("DejaVu Sans"));
        QVERIFY(qss.contains("12pt"));
        QVERIFY(qss.contains("border-radius: 10px"));
        QVERIFY(qss.contains("padding: 6px 11px"));
    }

    void saveRejectsMissingFolder()
    {
        NextgenThemeSpec spec = NextgenTheme::defaultSpec(false, Qt::blue);
        QString error;
        QVERIFY(!NextgenTheme::saveCustomTheme(QString(), spec, &error));
        QVERIFY(!error.isEmpty());
    }

    void styleSheetClampsValues()
    {
        NextgenThemeSpec spec = NextgenTheme::defaultSpec(true, Qt::red);
        spec.fontFamily = "DejaVu Sans";
        spec.fontSize = 100;
        spec.cornerRadius = -5;
        spec.density = 0;
        const QString qss = NextgenTheme::buildStyleSheet(spec);
        QVERIFY(qss.contains("24pt"));
        QVERIFY(qss.contains("border-radius: 0px"));
        QVERIFY(qss.contains("padding: 2px 6px"));
    }
};

QTEST_GUILESS_MAIN(NextgenThemeTest)

#include "NextgenTheme_test.moc"
