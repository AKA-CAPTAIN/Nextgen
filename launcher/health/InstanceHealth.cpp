// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Nextgen - Minecraft Launcher
 *  Copyright (C) 2026 Nextgen Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */

#include "InstanceHealth.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSettings>

#include "archive/ArchiveReader.h"

namespace InstanceHealth {

using Level = HealthFinding::Level;

static QVector<int> versionParts(const QString& version)
{
    // "1.21.11-" or "26.2-beta1": keep the leading number of every segment.
    static const QRegularExpression leadingDigits("^(\\d+)");
    QVector<int> parts;
    for (const QString& piece : version.split('.')) {
        const auto match = leadingDigits.match(piece);
        parts.append(match.hasMatch() ? match.captured(1).toInt() : 0);
    }
    return parts;
}

struct ParsedVersion {
    QVector<int> numbers;
    QString suffix;  // "-rc.1", "-beta", ... empty for a release
};

static ParsedVersion parseVersion(const QString& version)
{
    static const QRegularExpression segment("^(\\d+)(.*)$");
    ParsedVersion parsed;
    bool inSuffix = false;
    for (const QString& piece : version.split('.')) {
        if (inSuffix) {
            parsed.suffix += "." + piece;
            continue;
        }
        const auto match = segment.match(piece);
        if (!match.hasMatch()) {
            inSuffix = true;
            parsed.suffix += piece;
            continue;
        }
        parsed.numbers.append(match.captured(1).toInt());
        if (!match.captured(2).isEmpty()) {
            inSuffix = true;
            parsed.suffix += match.captured(2);
        }
    }
    return parsed;
}

static int compareVersions(const QString& a, const QString& b)
{
    const auto pa = parseVersion(a);
    const auto pb = parseVersion(b);
    const int count = qMax(pa.numbers.size(), pb.numbers.size());
    for (int i = 0; i < count; ++i) {
        const int x = i < pa.numbers.size() ? pa.numbers[i] : 0;
        const int y = i < pb.numbers.size() ? pb.numbers[i] : 0;
        if (x != y) {
            return x < y ? -1 : 1;
        }
    }
    // Same numbers: a release ("26.2") is newer than its pre-release ("26.2-rc.1").
    if (pa.suffix.isEmpty() && pb.suffix.isEmpty()) {
        return 0;
    }
    if (pa.suffix.isEmpty()) {
        return 1;
    }
    if (pb.suffix.isEmpty()) {
        return -1;
    }
    return pa.suffix.compare(pb.suffix);
}

bool rangeAllows(const QString& requirement, const QString& version)
{
    const QString req = requirement.trimmed();
    if (req.isEmpty() || req == "*") {
        return true;
    }
    for (const QString& clause : req.split(' ', Qt::SkipEmptyParts)) {
        QString op;
        QString target = clause;
        for (const QString& candidate : { ">=", "<=", ">", "<", "=", "~", "^" }) {
            if (clause.startsWith(candidate)) {
                op = candidate;
                target = clause.mid(candidate.length());
                break;
            }
        }
        // Anything we do not understand (OR groups, exotic operators) is
        // treated as "no constraint" so we never warn wrongly.
        if (target.contains('x') || target.contains('X')) {
            const auto targetParts = target.split('.');
            const auto versionPartsOf = version.split('.');
            for (int i = 0; i < targetParts.size(); ++i) {
                if (targetParts[i] == "x" || targetParts[i] == "X") {
                    break;
                }
                if (i >= versionPartsOf.size() || targetParts[i] != versionPartsOf[i]) {
                    return false;
                }
            }
            continue;
        }
        const int cmp = compareVersions(version, target);
        if (op.isEmpty() || op == "=") {
            if (cmp != 0)
                return false;
        } else if (op == ">=") {
            if (cmp < 0)
                return false;
        } else if (op == ">") {
            if (cmp <= 0)
                return false;
        } else if (op == "<=") {
            if (cmp > 0)
                return false;
        } else if (op == "<") {
            if (cmp >= 0)
                return false;
        } else if (op == "~") {
            const auto t = versionParts(target);
            const auto v = versionParts(version);
            if (cmp < 0)
                return false;
            if (t.size() >= 2 && v.size() >= 2 && (t[0] != v[0] || t[1] != v[1]))
                return false;
        } else if (op == "^") {
            const auto t = versionParts(target);
            const auto v = versionParts(version);
            if (cmp < 0)
                return false;
            if (!t.isEmpty() && !v.isEmpty() && t[0] != v[0])
                return false;
        }
    }
    return true;
}

ModMeta readModMeta(const QString& jarPath, QString* error)
{
    ModMeta meta;
    MMCZip::ArchiveReader reader(jarPath);
    const auto result = reader.parse([&meta](MMCZip::ArchiveReader::File* file) -> Result<bool> {
        const QString name = file->filename();
        if (name == "fabric.mod.json") {
            const auto data = file->readAll();
            if (data) {
                meta = parseFabricMetadata(*data);
            }
            return true;
        }
        if (name == "quilt.mod.json") {
            const auto data = file->readAll();
            if (data) {
                const auto loader = QJsonDocument::fromJson(*data).object().value("quilt_loader").toObject();
                meta.id = loader.value("id").toString();
                meta.version = loader.value("version").toString();
                meta.name = loader.value("metadata").toObject().value("name").toString();
                const auto mc = loader.value("depends").toObject().value("minecraft");
                if (mc.isString()) {
                    meta.minecraftRequirement = mc.toString();
                }
            }
            return true;
        }
        return false;
    });
    if (!result && error) {
        *error = result.error();
    }
    return meta;
}

ModMeta parseFabricMetadata(const QByteArray& json)
{
    ModMeta meta;
    const auto doc = QJsonDocument::fromJson(json);
    if (!doc.isObject()) {
        return meta;
    }
    const auto obj = doc.object();
    meta.id = obj.value("id").toString();
    meta.name = obj.value("name").toString();
    meta.version = obj.value("version").toString();
    const auto depends = obj.value("depends").toObject();
    const auto minecraft = depends.value("minecraft");
    if (minecraft.isString()) {
        meta.minecraftRequirement = minecraft.toString();
    } else if (minecraft.isArray()) {
        QStringList parts;
        for (const auto& value : minecraft.toArray()) {
            parts << value.toString();
        }
        meta.minecraftRequirement = parts.join(' ');
    }
    return meta;
}

int requiredJavaMajor(const QString& mcVersion)
{
    if (mcVersion.isEmpty()) {
        return 0;
    }
    if (compareVersions(mcVersion, "1.20.5") >= 0) {
        return 21;
    }
    if (compareVersions(mcVersion, "1.18") >= 0) {
        return 17;
    }
    if (compareVersions(mcVersion, "1.17") >= 0) {
        return 16;
    }
    return 8;
}

int parseJavaMajor(const QString& versionOutput)
{
    // Handles both `openjdk version "17.0.9"` and `java version "1.8.0_392"`.
    static const QRegularExpression re("version \\\"(\\d+)(?:\\.(\\d+))?");
    const auto match = re.match(versionOutput);
    if (!match.hasMatch()) {
        return 0;
    }
    const int first = match.captured(1).toInt();
    if (first == 1 && !match.captured(2).isEmpty()) {
        return match.captured(2).toInt();
    }
    return first;
}

QVector<HealthFinding> duplicateModFindings(const QMap<QString, QStringList>& modIds)
{
    QVector<HealthFinding> findings;
    for (auto it = modIds.cbegin(); it != modIds.cend(); ++it) {
        if (it.value().size() > 1) {
            findings.append({ Level::Critical, "duplicate-mod:" + it.key(), "The same mod is installed twice",
                              QString("%1 is provided by: %2").arg(it.key(), it.value().join(", ")), it.value() });
        }
    }
    return findings;
}

QVector<HealthFinding> checkInstance(const QString& instanceDir)
{
    QVector<HealthFinding> findings;
    const QFileInfo dir(instanceDir);
    if (!dir.isDir()) {
        findings.append({ Level::Critical, "missing-instance", "Instance folder not found", instanceDir });
        return findings;
    }

    QString mcVersion;
    QFile pack(QDir(instanceDir).filePath("mmc-pack.json"));
    if (pack.open(QIODevice::ReadOnly)) {
        const auto doc = QJsonDocument::fromJson(pack.readAll());
        for (const auto& component : doc.object().value("components").toArray()) {
            const auto obj = component.toObject();
            if (obj.value("uid").toString() == "net.minecraft") {
                mcVersion = obj.value("version").toString();
            }
        }
    }
    if (mcVersion.isEmpty()) {
        findings.append({ Level::Warning, "no-mc-version", "Could not detect the Minecraft version",
                          "mmc-pack.json is missing or has no net.minecraft component" });
    }

    QSettings cfg(QDir(instanceDir).filePath("instance.cfg"), QSettings::IniFormat);
    if (cfg.value("OverrideMemory", false).toBool()) {
        const int maxMem = cfg.value("MaxMemAlloc", 0).toInt();
        if (maxMem > 0 && maxMem < 2048) {
            findings.append({ Level::Warning,
                              "low-memory",
                              "Low memory allocation",
                              QString("%1 MB is below the recommended 2 GB minimum").arg(maxMem),
                              {},
                              "memory" });
        }
    }

    const QString javaPath = cfg.value("JavaPath").toString();
    const bool overrideJava = cfg.value("OverrideJavaLocation", false).toBool();
    const QString javaExe = (overrideJava && !javaPath.isEmpty()) ? javaPath : QStringLiteral("java");
    QProcess java;
    java.start(javaExe, { "-version" });
    if (java.waitForFinished(3000)) {
        const QString output = QString::fromUtf8(java.readAllStandardError()) + QString::fromUtf8(java.readAllStandardOutput());
        const int major = parseJavaMajor(output);
        const int required = requiredJavaMajor(mcVersion);
        if (major > 0 && required > 0 && major < required) {
            findings.append({ Level::Critical,
                              "java-too-old",
                              "Java is too old for this Minecraft version",
                              QString("Java %1 found, Java %2+ is needed for Minecraft %3").arg(major).arg(required).arg(mcVersion),
                              {},
                              "java" });
        }
    } else {
        findings.append({ Level::Warning, "java-missing", "No Java runtime found", javaExe, {}, "java" });
    }

    QString gameDir = QDir(instanceDir).filePath("minecraft");
    if (!QDir(gameDir).exists()) {
        gameDir = QDir(instanceDir).filePath(".minecraft");
    }
    // The most recent crash report is often the best clue.
    const QDir crashDir(QDir(gameDir).filePath("crash-reports"));
    if (crashDir.exists()) {
        const auto reports = crashDir.entryInfoList({ "*.txt" }, QDir::Files, QDir::Time);
        if (!reports.isEmpty()) {
            QFile report(reports.first().absoluteFilePath());
            if (report.open(QIODevice::ReadOnly)) {
                const QString text = QString::fromUtf8(report.read(512 * 1024));
                findings += analyzeCrashReport(text);
            }
        }
    }

    const QDir modsDir(QDir(gameDir).filePath("mods"));
    if (!modsDir.exists()) {
        findings.append({ Level::Info, "no-mods-dir", "No mods folder", "This instance has no mods/ directory" });
        return findings;
    }

    QMap<QString, QStringList> modIds;
    QStringList disabledFiles;
    for (const QFileInfo& info : modsDir.entryInfoList(QDir::Files)) {
        const QString name = info.fileName();
        if (name.endsWith(".disabled")) {
            disabledFiles.append(name);
            continue;
        }
        if (!name.endsWith(".jar")) {
            findings.append({ Level::Info, "odd-mod-file:" + name, "Unexpected file in mods/", name });
            continue;
        }
        QString error;
        const ModMeta meta = readModMeta(info.absoluteFilePath(), &error);
        if (!error.isEmpty()) {
            findings.append({ Level::Warning, "bad-jar:" + name, "Could not read mod file", error });
            continue;
        }
        if (meta.id.isEmpty()) {
            continue;
        }
        modIds[meta.id].append(name);
        if (!mcVersion.isEmpty() && !meta.minecraftRequirement.isEmpty() && !rangeAllows(meta.minecraftRequirement, mcVersion)) {
            findings.append({ Level::Warning, "mc-range:" + name, "Mod may not support this Minecraft version",
                              QString("%1 (%2) wants Minecraft %3, the instance is %4")
                                  .arg(meta.name.isEmpty() ? meta.id : meta.name, name, meta.minecraftRequirement, mcVersion) });
        }
    }
    findings += duplicateModFindings(modIds);
    findings += knownConflictFindings(modIds);
    if (!disabledFiles.isEmpty()) {
        findings.append({ Level::Info, "disabled-mods", "Disabled mods",
                          QString("%1 disabled mod file(s). Enable one if it was turned off by accident.").arg(disabledFiles.size()),
                          disabledFiles, "enable-mods" });
    }
    return findings;
}

namespace {

struct ConflictRule {
    const char* first;
    const char* second;
    const char* why;
};

// Pairs that are known to fight each other in a mods folder.
constexpr ConflictRule g_conflicts[] = {
    { "sodium", "embeddium", "Both are renderer replacements; keep one" },
    { "sodium", "optifine", "OptiFine and Sodium rewrite the same rendering code" },
    { "embeddium", "optifine", "OptiFine and Embeddium rewrite the same rendering code" },
    { "lithium", "canary", "Both rewrite the same game logic; keep one" },
    { "iris", "optifine", "OptiFine and Iris both patch shader support" },
    { "rubidium", "sodium", "Forge and Fabric renderers in one instance usually means a mixed pack" },
    { "betterfps", "sodium", "Old optimization mods conflict with modern renderers" },
};

QString joinIds(const QString& id, const QStringList& files)
{
    return QString("%1 (%2)").arg(id, files.join(", "));
}

// Pulls a plausible mod name out of a crash stack line or message.
QString suspectFromText(const QString& text)
{
    static const QRegularExpression patterns[] = {
        QRegularExpression("Mod ID[: ]+['\"]?([a-zA-Z0-9_-]+)"),
        QRegularExpression("mod ['\"]([a-zA-Z0-9_-]+)['\"]"),
        QRegularExpression("from mod ([a-zA-Z0-9_-]+)"),
        QRegularExpression("([a-zA-Z0-9_-]+)\\.jar"),
        QRegularExpression("net\\.minecraftforge\\.fml\\.loading\\.([a-zA-Z0-9_]+)"),
    };
    for (const auto& re : patterns) {
        const auto match = re.match(text);
        if (match.hasMatch()) {
            return match.captured(1);
        }
    }
    return {};
}

}  // namespace

QVector<HealthFinding> knownConflictFindings(const QMap<QString, QStringList>& modIds)
{
    QVector<HealthFinding> findings;
    for (const auto& rule : g_conflicts) {
        const bool hasFirst = modIds.contains(rule.first);
        const bool hasSecond = modIds.contains(rule.second);
        if (!hasFirst || !hasSecond) {
            continue;
        }
        findings.append({ Level::Critical, QString("conflict:%1:%2").arg(rule.first, rule.second), "Two mods that cannot work together",
                          QString("%1 and %2 are both installed. %3: %4 / %5")
                              .arg(rule.first, rule.second, rule.why, joinIds(rule.first, modIds[rule.first]),
                                   joinIds(rule.second, modIds[rule.second])),
                          modIds[rule.second] });
    }
    return findings;
}

QVector<HealthFinding> analyzeCrashReport(const QString& text)
{
    QVector<HealthFinding> findings;
    if (text.trimmed().isEmpty()) {
        return findings;
    }
    const QString suspect = suspectFromText(text);

    if (text.contains("OutOfMemoryError") || text.contains("Java heap space")) {
        findings.append({ Level::Critical, "crash:out-of-memory", "The game ran out of memory",
                          "Raise the maximum memory of the instance or remove heavy mods/resource packs." });
    }
    if (text.contains("Duplicate mods") || text.contains("duplicate mod") || text.contains("Found duplicate")) {
        findings.append({ Level::Critical, "crash:duplicate-mods", "The game crashed on duplicate mods",
                          "Two files provide the same mod. Remove one of them in mods/." });
    }
    if (text.contains("Mixin apply failed") || text.contains("MixinTransformerError") || text.contains("mixin.injection") ||
        text.contains("InvalidMixinException")) {
        findings.append({ Level::Critical, "crash:mixin", "A Mixin failed to apply",
                          (suspect.isEmpty() ? QString("A mod injects code that conflicts with another.")
                                             : QString("The suspect mod is %1 (or its target).").arg(suspect)) +
                              " Disable it or update it for this Minecraft version." });
    }
    if (text.contains("Incompatible mod set") || text.contains("requires minecraft") || text.contains("requires version")) {
        findings.append({ Level::Warning, "crash:incompatible", "Mods disagree about versions",
                          (suspect.isEmpty() ? QString() : QString("%1 is involved. ").arg(suspect)) +
                              "Install mods built for this exact Minecraft version and loader." });
    }
    if (text.contains("NoSuchMethodError") || text.contains("NoClassDefFoundError") || text.contains("ClassNotFoundException")) {
        findings.append({ Level::Warning, "crash:class-mismatch", "A mod was built for another version",
                          (suspect.isEmpty() ? QString("A class is missing.") : QString("The suspect mod is %1.").arg(suspect)) +
                              " Usually one mod targets an older game or loader than you run." });
    }
    if (text.contains("has failed to load correctly") || text.contains("LoadingFailedException") || text.contains("Failed to load mod")) {
        findings.append({ Level::Critical, "crash:load-failed", "A mod failed to load",
                          (suspect.isEmpty() ? QString() : QString("The suspect mod is %1. ").arg(suspect)) +
                              "Check its dependencies and its log lines in latest.log." });
    }
    if (findings.isEmpty()) {
        findings.append({ Level::Info, "crash:unknown", "A crash report was found but no known pattern matched",
                          "Open the report for the first \"Exception\" block; it usually names the mod." });
    }
    return findings;
}

}  // namespace InstanceHealth
