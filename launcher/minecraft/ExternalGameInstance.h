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

#include <QMap>
#include <QString>
#include <QStringList>

#include "minecraft/MinecraftInstance.h"

/// An instance that launches an arbitrary executable instead of Minecraft.
/// Captured output is shown in the regular instance console.
class ExternalGameInstance : public MinecraftInstance {
    Q_OBJECT

   public:
    ExternalGameInstance(SettingsObject* globalSettings, std::unique_ptr<SettingsObject> settings, const QString& rootDir);
    ~ExternalGameInstance() override = default;

    static constexpr const char* InstanceType = "ExternalGame";

    void loadSpecificSettings() override;
    void saveNow() override;
    QSet<QString> traits() const override;
    bool canLaunch() const override;
    bool canEdit() const override { return true; }
    bool canExport() const override { return true; }
    QString gameRoot() const override;
    QString instanceConfigFolder() const override;
    QList<Task::Ptr> createUpdateTask() override;
    LaunchTask* createLaunchTask(AuthSessionPtr account, MinecraftTarget::Ptr targetToJoin) override;
    QStringList extraArguments() override;
    QMap<QString, QString> getVariables() override;
    QProcessEnvironment createEnvironment() override;
    QProcessEnvironment createLaunchEnvironment() override;
    QStringList getLogFileSearchPaths() override;
    QString getStatusbarDescription() override;
    void populateLaunchMenu(QMenu* menu) override;

    QString executable() const;
    QStringList launchCommand() const;
    QString workingDirectory() const;

    static QString expandTokens(const QString& text, const QString& instanceDir, const QString& gameDir);
    static QStringList commandLine(const QString& executable, const QString& arguments, const QString& instanceDir, const QString& gameDir);
    static QMap<QString, QString> parseEnvironment(const QString& text, const QString& instanceDir = {}, const QString& gameDir = {});
    static bool isHorizonExecutable(const QString& executable);
    static QString detectHorizonLauncher(const QStringList& extraDirs = {});
    static bool writeInstanceConfig(const QString& instanceDir,
                                    const QString& name,
                                    const QString& executable,
                                    const QString& arguments,
                                    const QString& workDir,
                                    const QString& gameDir,
                                    const QString& environment,
                                    const QString& iconKey = "default");
};
