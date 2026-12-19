// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "ExternalGameInstance.h"

#include <QDir>
#include <QFileInfo>
#include <QMenu>
#include <QProcess>
#include <QStandardPaths>

#include "Application.h"
#include "FileSystem.h"
#include "LoggedProcess.h"
#include "MessageLevel.h"
#include "java/JavaUtils.h"
#include "launch/LaunchStep.h"
#include "launch/LaunchTask.h"
#include "settings/INISettingsObject.h"

namespace {

class ExternalLaunchStep : public LaunchStep {
   public:
    ExternalLaunchStep(LaunchTask* parent,
                       QString program,
                       QStringList arguments,
                       QString workingDirectory,
                       QProcessEnvironment environment)
        : LaunchStep(parent)
        , m_program(std::move(program))
        , m_arguments(std::move(arguments))
        , m_workingDirectory(std::move(workingDirectory))
        , m_environment(std::move(environment))
    {
        connect(&m_process, &LoggedProcess::log, this,
                [this](const QStringList& lines, MessageLevel level) { emit logLines(lines, level); });
        connect(&m_process, &LoggedProcess::stateChanged, this, [this](LoggedProcess::State state) {
            switch (state) {
                case LoggedProcess::FailedToStart:
                    emit logLine(tr("Could not start external game: %1").arg(m_process.errorString()), MessageLevel::Fatal);
                    emitFailed(tr("Could not start external game: %1").arg(m_process.errorString()));
                    break;
                case LoggedProcess::Running:
                    emit logLine(tr("External game process ID: %1").arg(m_process.processId()), MessageLevel::Launcher);
                    m_parent->setPid(m_process.processId());
                    m_parent->instance()->setMinecraftRunning(true);
                    emit readyForLaunch();
                    break;
                case LoggedProcess::Finished: {
                    const int exitCode = m_process.exitCode();
                    m_parent->setPid(-1);
                    m_parent->instance()->setMinecraftRunning(false);
                    if (exitCode != 0) {
                        emit logLine(tr("External game exited with code %1").arg(exitCode), MessageLevel::Error);
                        emitFailed(tr("External game exited with code %1").arg(exitCode));
                        return;
                    }
                    emitSucceeded();
                    break;
                }
                case LoggedProcess::Crashed:
                    m_parent->setPid(-1);
                    m_parent->instance()->setMinecraftRunning(false);
                    emitFailed(tr("External game crashed."));
                    break;
                case LoggedProcess::Aborted:
                    m_parent->setPid(-1);
                    m_parent->instance()->setMinecraftRunning(false);
                    emitFailed(tr("External game was stopped."));
                    break;
                default:
                    break;
            }
        });
    }

    void executeTask() override
    {
        if (m_program.isEmpty()) {
            const char* reason = QT_TR_NOOP("No executable is configured for this external game instance.");
            emit logLine(tr(reason), MessageLevel::Fatal);
            emitFailed(tr(reason));
            return;
        }

        emit logLine(tr("Working directory:\n  %1").arg(m_workingDirectory), MessageLevel::Launcher);
        emit logLine(tr("Command:\n  %1").arg((QStringList{ m_program } + m_arguments).join(' ')), MessageLevel::Launcher);

        m_process.setProcessEnvironment(m_environment);
        m_process.setWorkingDirectory(m_workingDirectory);
        m_process.setDetachable(true);
        m_process.start(m_program, m_arguments);
    }

    bool abort() override
    {
        const auto state = m_process.state();
        if (state == LoggedProcess::Running || state == LoggedProcess::Starting) {
            m_process.kill();
        }
        return true;
    }

   private:
    LoggedProcess m_process;
    QString m_program;
    QStringList m_arguments;
    QString m_workingDirectory;
    QProcessEnvironment m_environment;
};

}  // namespace

ExternalGameInstance::ExternalGameInstance(SettingsObject* globalSettings, std::unique_ptr<SettingsObject> settings, const QString& rootDir)
    : MinecraftInstance(globalSettings, std::move(settings), rootDir)
{}

void ExternalGameInstance::loadSpecificSettings()
{
    if (isSpecificSettingsLoaded()) {
        return;
    }

    MinecraftInstance::loadSpecificSettings();

    m_settings->registerSetting("ExternalExecutable", "");
    m_settings->registerSetting("ExternalArguments", "");
    m_settings->registerSetting("ExternalWorkDir", "");
    m_settings->registerSetting("ExternalGameDir", "");
    m_settings->registerSetting("ExternalEnv", "");

    if (m_settings->get("InstanceType").toString() != InstanceType) {
        m_settings->set("InstanceType", InstanceType);
    }

    setSpecificSettingsLoaded(true);
}

void ExternalGameInstance::saveNow() {}

QSet<QString> ExternalGameInstance::traits() const
{
    return { InstanceType };
}

bool ExternalGameInstance::canLaunch() const
{
    return !isRunning() && !executable().isEmpty();
}

QString ExternalGameInstance::executable() const
{
    const QString raw = m_settings->get("ExternalExecutable").toString().trimmed();
    if (raw.isEmpty()) {
        return {};
    }
    return expandTokens(raw, instanceRoot(), gameRoot());
}

QString ExternalGameInstance::gameRoot() const
{
    const QString configured = m_settings->get("ExternalGameDir").toString().trimmed();
    if (configured.isEmpty()) {
        return instanceRoot();
    }
    QString expanded = expandTokens(configured, instanceRoot(), instanceRoot());
    if (QDir::isRelativePath(expanded)) {
        expanded = FS::PathCombine(instanceRoot(), expanded);
    }
    return QDir::cleanPath(expanded);
}

QString ExternalGameInstance::instanceConfigFolder() const
{
    return FS::PathCombine(gameRoot(), "config");
}

QList<Task::Ptr> ExternalGameInstance::createUpdateTask()
{
    return {};
}

LaunchTask* ExternalGameInstance::createLaunchTask(AuthSessionPtr, MinecraftTarget::Ptr)
{
    auto process = LaunchTask::create(this);
    auto* pptr = process.get();

    const QStringList command = launchCommand();
    const QString program = command.isEmpty() ? QString() : command.first();
    const QStringList arguments = command.mid(1);
    const QString workDir = workingDirectory();
    auto environment = createLaunchEnvironment();

    process->appendStep(makeShared<ExternalLaunchStep>(pptr, program, arguments, workDir, environment));

    return process.release();
}

QStringList ExternalGameInstance::extraArguments()
{
    return {};
}

QMap<QString, QString> ExternalGameInstance::getVariables()
{
    QMap<QString, QString> out;
    out.insert("INST_NAME", name());
    out.insert("INST_ID", id());
    out.insert("INST_DIR", QDir::toNativeSeparators(QDir(instanceRoot()).absolutePath()));
    out.insert("INST_MC_DIR", QDir::toNativeSeparators(QDir(gameRoot()).absolutePath()));
    out.insert("NO_COLOR", "1");
    return out;
}

QProcessEnvironment ExternalGameInstance::createEnvironment()
{
    QProcessEnvironment env = CleanEnviroment();
    const auto variables = getVariables();
    for (auto it = variables.begin(); it != variables.end(); ++it) {
        env.insert(it.key(), it.value());
    }
    const auto custom = parseEnvironment(m_settings->get("ExternalEnv").toString(), instanceRoot(), gameRoot());
    for (auto it = custom.begin(); it != custom.end(); ++it) {
        env.insert(it.key(), it.value());
    }
    return env;
}

QProcessEnvironment ExternalGameInstance::createLaunchEnvironment()
{
    return createEnvironment();
}

QStringList ExternalGameInstance::getLogFileSearchPaths()
{
    return { FS::PathCombine(gameRoot(), "logs") };
}

QString ExternalGameInstance::getStatusbarDescription()
{
    const QString exe = executable();
    if (exe.isEmpty()) {
        return tr("External game (not configured)");
    }
    return tr("External game: %1").arg(QFileInfo(exe).fileName());
}

void ExternalGameInstance::populateLaunchMenu(QMenu* menu)
{
    QAction* play = menu->addAction(tr("&Play"));
    play->setShortcut(QKeySequence::Open);
    connect(play, &QAction::triggered, this, [this] { APPLICATION->launch(this); });
}

QStringList ExternalGameInstance::launchCommand() const
{
    const QString rawExe = m_settings->get("ExternalExecutable").toString().trimmed();
    const QString rawArgs = m_settings->get("ExternalArguments").toString();
    QString exe = expandTokens(rawExe, instanceRoot(), gameRoot());
    if (!exe.isEmpty() && !QFileInfo(exe).isAbsolute() && !exe.contains('/')) {
        const QString resolved = QStandardPaths::findExecutable(exe);
        if (!resolved.isEmpty()) {
            exe = resolved;
        }
    }
    QStringList result;
    if (!exe.isEmpty()) {
        result.append(exe);
    }
    for (const QString& token : QProcess::splitCommand(rawArgs)) {
        result.append(expandTokens(token, instanceRoot(), gameRoot()));
    }
    return result;
}

QString ExternalGameInstance::workingDirectory() const
{
    QString configured = m_settings->get("ExternalWorkDir").toString().trimmed();
    if (configured.isEmpty()) {
        return gameRoot();
    }
    configured = expandTokens(configured, instanceRoot(), gameRoot());
    if (QDir::isRelativePath(configured)) {
        configured = FS::PathCombine(instanceRoot(), configured);
    }
    return QDir::cleanPath(configured);
}

QString ExternalGameInstance::expandTokens(const QString& text, const QString& instanceDir, const QString& gameDir)
{
    QString out = text;
    out.replace("{instanceDir}", QDir::cleanPath(instanceDir));
    out.replace("{mcDir}", QDir::cleanPath(gameDir));
    return out;
}

QStringList ExternalGameInstance::commandLine(const QString& executable,
                                              const QString& arguments,
                                              const QString& instanceDir,
                                              const QString& gameDir)
{
    QStringList result;
    const QString exe = expandTokens(executable.trimmed(), instanceDir, gameDir);
    if (!exe.isEmpty()) {
        result.append(exe);
    }
    for (const QString& token : QProcess::splitCommand(arguments)) {
        result.append(expandTokens(token, instanceDir, gameDir));
    }
    return result;
}

QMap<QString, QString> ExternalGameInstance::parseEnvironment(const QString& text, const QString& instanceDir, const QString& gameDir)
{
    QMap<QString, QString> out;
    for (const QString& rawLine : text.split('\n')) {
        const QString line = rawLine.trimmed();
        if (line.isEmpty() || line.startsWith('#')) {
            continue;
        }
        const int eq = line.indexOf('=');
        if (eq <= 0) {
            continue;
        }
        const QString key = line.left(eq).trimmed();
        const QString value = expandTokens(line.mid(eq + 1), instanceDir, gameDir);
        if (!key.isEmpty()) {
            out.insert(key, value);
        }
    }
    return out;
}

bool ExternalGameInstance::isHorizonExecutable(const QString& executable)
{
    const QString name = QFileInfo(executable).fileName().toLower();
    return name == "horizon-launcher" || name == "horizon-launcher.exe";
}

QString ExternalGameInstance::detectHorizonLauncher(const QStringList& extraDirs)
{
    const QString found = QStandardPaths::findExecutable("horizon-launcher");
    if (!found.isEmpty()) {
        return found;
    }

    QStringList dirs = extraDirs;
    dirs << FS::PathCombine(QDir::homePath(), ".local/bin") << "/usr/local/bin" << "/usr/bin";
    for (const QString& dir : dirs) {
        if (dir.isEmpty()) {
            continue;
        }
        const QFileInfo candidate(FS::PathCombine(dir, "horizon-launcher"));
        if (candidate.exists() && candidate.isExecutable()) {
            return candidate.absoluteFilePath();
        }
    }
    return {};
}

bool ExternalGameInstance::writeInstanceConfig(const QString& instanceDir,
                                               const QString& name,
                                               const QString& executable,
                                               const QString& arguments,
                                               const QString& workDir,
                                               const QString& gameDir,
                                               const QString& environment,
                                               const QString& iconKey)
{
    if (instanceDir.isEmpty() || name.trimmed().isEmpty()) {
        return false;
    }
    if (!QDir().mkpath(instanceDir)) {
        return false;
    }

    const QString configPath = FS::PathCombine(instanceDir, "instance.cfg");
    INISettingsObject settings(configPath);
    settings.registerSetting("InstanceType", "");
    settings.registerSetting("name", "");
    settings.registerSetting("iconKey", "default");
    settings.registerSetting("ExternalExecutable", "");
    settings.registerSetting("ExternalArguments", "");
    settings.registerSetting("ExternalWorkDir", "");
    settings.registerSetting("ExternalGameDir", "");
    settings.registerSetting("ExternalEnv", "");
    settings.set("InstanceType", QString::fromLatin1(InstanceType));
    settings.set("name", name.trimmed());
    settings.set("iconKey", iconKey.isEmpty() ? QString("default") : iconKey);
    settings.set("ExternalExecutable", executable.trimmed());
    settings.set("ExternalArguments", arguments);
    settings.set("ExternalWorkDir", workDir);
    settings.set("ExternalGameDir", gameDir);
    settings.set("ExternalEnv", environment);
    return QFileInfo::exists(configPath);
}
