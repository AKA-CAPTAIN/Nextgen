#include <QTest>

#include <health/InstanceHealth.h>
#include <health/InstanceHealthFix.h>

class InstanceHealthTest : public QObject {
    Q_OBJECT
   private slots:
    void fabricMetadata()
    {
        const auto meta = InstanceHealth::parseFabricMetadata(
            R"({"id":"sodium","name":"Sodium","version":"0.6.0","depends":{"minecraft":">=1.21 <1.21.2"}})");
        QCOMPARE(meta.id, QString("sodium"));
        QCOMPARE(meta.name, QString("Sodium"));
        QCOMPARE(meta.minecraftRequirement, QString(">=1.21 <1.21.2"));
    }

    void fabricMetadataArrayRequirement()
    {
        const auto meta = InstanceHealth::parseFabricMetadata(R"({"id":"x","depends":{"minecraft":[">=1.20.1","<1.21"]}})");
        QCOMPARE(meta.minecraftRequirement, QString(">=1.20.1 <1.21"));
    }

    void fabricMetadataGarbage()
    {
        const auto meta = InstanceHealth::parseFabricMetadata("not json at all");
        QVERIFY(meta.id.isEmpty());
    }

    void javaRequirements()
    {
        QCOMPARE(InstanceHealth::requiredJavaMajor("1.20.4"), 17);
        QCOMPARE(InstanceHealth::requiredJavaMajor("1.21.11"), 21);
        QCOMPARE(InstanceHealth::requiredJavaMajor("1.16.5"), 8);
        QCOMPARE(InstanceHealth::requiredJavaMajor(""), 0);
    }

    void javaVersionParsing()
    {
        QCOMPARE(InstanceHealth::parseJavaMajor("java version \"1.8.0_392\""), 8);
        QCOMPARE(InstanceHealth::parseJavaMajor("openjdk version \"17.0.9\" 2023-10-17"), 17);
        QCOMPARE(InstanceHealth::parseJavaMajor("openjdk version \"21.0.2\" 2024-01-16"), 21);
        QCOMPARE(InstanceHealth::parseJavaMajor("no version here"), 0);
    }

    void versionRanges()
    {
        QVERIFY(InstanceHealth::rangeAllows(">=1.21 <1.21.2", "1.21.1"));
        QVERIFY(!InstanceHealth::rangeAllows(">=1.21 <1.21.2", "1.21.11"));
        QVERIFY(InstanceHealth::rangeAllows("1.20.x", "1.20.6"));
        QVERIFY(!InstanceHealth::rangeAllows("1.20.x", "1.21"));
        QVERIFY(InstanceHealth::rangeAllows("*", "anything"));
        QVERIFY(InstanceHealth::rangeAllows("", "1.21"));
        QVERIFY(InstanceHealth::rangeAllows("~1.21.1", "1.21.4"));
        QVERIFY(!InstanceHealth::rangeAllows("~1.21.1", "1.22"));
        // beta markers and snapshots must not become "0"
        QVERIFY(InstanceHealth::rangeAllows(">=1.21.11- <1.21.12-", "1.21.11"));
        QVERIFY(InstanceHealth::rangeAllows("~26.2-", "26.2"));
        QVERIFY(InstanceHealth::rangeAllows(">=26.2-rc.1", "26.2"));
        QVERIFY(!InstanceHealth::rangeAllows(">=26.3-rc.1", "26.2"));
    }

    void knownConflicts()
    {
        QMap<QString, QStringList> modIds;
        modIds["sodium"] = { "sodium.jar" };
        modIds["optifine"] = { "OptiFine.jar" };
        const auto findings = InstanceHealth::knownConflictFindings(modIds);
        QCOMPARE(findings.size(), 1);
        QCOMPARE(findings[0].level, HealthFinding::Level::Critical);
        QVERIFY(findings[0].detail.contains("OptiFine.jar"));
    }

    void crashReportOutOfMemory()
    {
        const auto findings = InstanceHealth::analyzeCrashReport("java.lang.OutOfMemoryError: Java heap space");
        QCOMPARE(findings.size(), 1);
        QCOMPARE(findings[0].id, QString("crash:out-of-memory"));
    }

    void crashReportMixinNamesSuspect()
    {
        const auto findings = InstanceHealth::analyzeCrashReport(
            "InvalidMixinException: Mixin apply failed\nMod ID: sodium\norg.spongepowered.asm.mixin.injection");
        bool found = false;
        for (const auto& f : findings) {
            if (f.id == "crash:mixin" && f.detail.contains("sodium"))
                found = true;
        }
        QVERIFY(found);
    }

    void crashReportUnknownIsInfo()
    {
        const auto findings = InstanceHealth::analyzeCrashReport("some random stack trace");
        QCOMPARE(findings.size(), 1);
        QCOMPARE(findings[0].id, QString("crash:unknown"));
        QCOMPARE(findings[0].level, HealthFinding::Level::Info);
    }

    void emptyCrashReportHasNoFindings() { QVERIFY(InstanceHealth::analyzeCrashReport("   ").isEmpty()); }

    void disableAndEnableModFile()
    {
        QTemporaryDir root;
        QDir().mkpath(root.path() + "/minecraft/mods");
        QFile jar(root.path() + "/minecraft/mods/a.jar");
        QVERIFY(jar.open(QIODevice::WriteOnly));
        jar.write("jar");
        jar.close();

        const QString disabled = InstanceHealthFix::disableModFile(root.path(), "a.jar");
        QCOMPARE(disabled, QString("a.jar.disabled"));
        QVERIFY(!QFileInfo::exists(root.path() + "/minecraft/mods/a.jar"));
        QVERIFY(QFileInfo::exists(root.path() + "/minecraft/mods/a.jar.disabled"));

        QVERIFY(InstanceHealthFix::enableModFile(root.path(), "a.jar.disabled"));
        QVERIFY(QFileInfo::exists(root.path() + "/minecraft/mods/a.jar"));
    }

    void disableMissingModFileFails()
    {
        QTemporaryDir root;
        QDir().mkpath(root.path() + "/minecraft/mods");
        QVERIFY(InstanceHealthFix::disableModFile(root.path(), "nope.jar").isEmpty());
        QVERIFY(!InstanceHealthFix::enableModFile(root.path(), "nope.jar.disabled"));
        QVERIFY(InstanceHealthFix::modsDir("/nonexistent").isEmpty());
    }

    void checkInstanceOffersFixActions()
    {
        QTemporaryDir root;
        QDir().mkpath(root.path() + "/minecraft/mods");
        QFile disabled(root.path() + "/minecraft/mods/old.jar.disabled");
        QVERIFY(disabled.open(QIODevice::WriteOnly));
        disabled.write("jar");
        disabled.close();
        QFile cfg(root.path() + "/instance.cfg");
        QVERIFY(cfg.open(QIODevice::WriteOnly));
        cfg.write("[General]\nOverrideMemory=true\nMaxMemAlloc=1024\nOverrideJavaLocation=true\nJavaPath=/nonexistent/java\n");
        cfg.close();

        const auto findings = InstanceHealth::checkInstance(root.path());
        bool memoryFix = false, javaFix = false, enableFix = false;
        for (const auto& f : findings) {
            if (f.id == "low-memory" && f.action == "memory")
                memoryFix = true;
            if (f.id == "java-missing" && f.action == "java")
                javaFix = true;
            if (f.id == "disabled-mods" && f.action == "enable-mods" && f.fixableFiles.contains("old.jar.disabled"))
                enableFix = true;
        }
        QVERIFY(memoryFix);
        QVERIFY(javaFix);
        QVERIFY(enableFix);
    }

    void duplicateMods()
    {
        QMap<QString, QStringList> modIds;
        modIds["sodium"] = { "sodium-1.jar", "sodium-2.jar" };
        modIds["lithium"] = { "lithium.jar" };
        const auto findings = InstanceHealth::duplicateModFindings(modIds);
        QCOMPARE(findings.size(), 1);
        QCOMPARE(findings[0].level, HealthFinding::Level::Critical);
        QVERIFY(findings[0].detail.contains("sodium-1.jar"));
    }
};

QTEST_GUILESS_MAIN(InstanceHealthTest)

#include "InstanceHealth_test.moc"
