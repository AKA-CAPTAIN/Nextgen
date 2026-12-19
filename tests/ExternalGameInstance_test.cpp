// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 */

#include <QTest>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include "minecraft/ExternalGameInstance.h"
#include "settings/INISettingsObject.h"

class ExternalGameInstanceTest : public QObject {
    Q_OBJECT
   private slots:
    void expandsTokens()
    {
        QCOMPARE(ExternalGameInstance::expandTokens("--dir={mcDir}/saves --root {instanceDir}", "/inst/game", "/inst/game/world"),
                 QString("--dir=/inst/game/world/saves --root /inst/game"));
        QCOMPARE(ExternalGameInstance::expandTokens("plain", "/a", "/b"), QString("plain"));
    }

    void buildsCommandLine()
    {
        const auto cmd = ExternalGameInstance::commandLine("/opt/game", "--data \"{mcDir}/my data\" {instanceDir} --flag", "/inst/game",
                                                           "/inst/game/data");
        QCOMPARE(cmd.size(), 5);
        QCOMPARE(cmd[0], QString("/opt/game"));
        QCOMPARE(cmd[1], QString("--data"));
        QCOMPARE(cmd[2], QString("/inst/game/data/my data"));
        QCOMPARE(cmd[3], QString("/inst/game"));
        QCOMPARE(cmd[4], QString("--flag"));

        const auto empty = ExternalGameInstance::commandLine("", "  ", "/a", "/b");
        QVERIFY(empty.isEmpty());
    }

    void parsesEnvironment()
    {
        const auto env = ExternalGameInstance::parseEnvironment(
            "# comment\n\nFOO=bar\nEMPTY=\nDATA={mcDir}/x\nBADLINE\n=noname\nROOT={instanceDir}", "/inst/game", "/inst/game/data");
        QCOMPARE(env.size(), 4);
        QCOMPARE(env.value("FOO"), QString("bar"));
        QVERIFY(env.contains("EMPTY"));
        QCOMPARE(env.value("DATA"), QString("/inst/game/data/x"));
        QCOMPARE(env.value("ROOT"), QString("/inst/game"));
    }

    void recognizesHorizonExecutable()
    {
        QVERIFY(ExternalGameInstance::isHorizonExecutable("/usr/bin/horizon-launcher"));
        QVERIFY(ExternalGameInstance::isHorizonExecutable("C:/Games/Horizon-Launcher.exe"));
        QVERIFY(!ExternalGameInstance::isHorizonExecutable("/usr/bin/horizon"));
        QVERIFY(!ExternalGameInstance::isHorizonExecutable(""));
    }

    void detectsHorizonLauncher()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString candidate = QDir(dir.path()).filePath("horizon-launcher");
        QFile file(candidate);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("#!/bin/sh\n");
        file.close();
        QVERIFY(file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        QCOMPARE(ExternalGameInstance::detectHorizonLauncher({ dir.path() }), QFileInfo(candidate).absoluteFilePath());
        QVERIFY(ExternalGameInstance::detectHorizonLauncher({ QDir(dir.path()).filePath("nope") }).isEmpty());
    }

    void writesInstanceConfig()
    {
        QTemporaryDir root;
        QVERIFY(root.isValid());
        const QString instanceDir = QDir(root.path()).filePath("My Game");
        QVERIFY(!ExternalGameInstance::writeInstanceConfig(instanceDir, "", "/bin/true", "", "", "", ""));
        QVERIFY(ExternalGameInstance::writeInstanceConfig(instanceDir, "My Game", "/bin/echo", "hello {mcDir}", "{instanceDir}", "data",
                                                          "FOO=bar"));
        QVERIFY(QFileInfo::exists(QDir(instanceDir).filePath("instance.cfg")));

        INISettingsObject settings(QDir(instanceDir).filePath("instance.cfg"));
        settings.registerSetting("InstanceType", "");
        settings.registerSetting("name", "");
        settings.registerSetting("ExternalExecutable", "");
        settings.registerSetting("ExternalArguments", "");
        settings.registerSetting("ExternalWorkDir", "");
        settings.registerSetting("ExternalGameDir", "");
        settings.registerSetting("ExternalEnv", "");
        QCOMPARE(settings.get("InstanceType").toString(), QString("ExternalGame"));
        QCOMPARE(settings.get("name").toString(), QString("My Game"));
        QCOMPARE(settings.get("ExternalExecutable").toString(), QString("/bin/echo"));
        QCOMPARE(settings.get("ExternalArguments").toString(), QString("hello {mcDir}"));
        QCOMPARE(settings.get("ExternalWorkDir").toString(), QString("{instanceDir}"));
        QCOMPARE(settings.get("ExternalGameDir").toString(), QString("data"));
        QCOMPARE(settings.get("ExternalEnv").toString(), QString("FOO=bar"));
    }
};

QTEST_GUILESS_MAIN(ExternalGameInstanceTest)

#include "ExternalGameInstance_test.moc"
