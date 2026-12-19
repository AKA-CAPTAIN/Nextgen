#include <QTest>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include <modplatform/PerfModInjection.h>

class PerfModInjectionTest : public QObject {
    Q_OBJECT
   private slots:
    void catalogMatchesLoader()
    {
        const auto fabric = PerfModInjection::catalogFor("fabric");
        const auto forge = PerfModInjection::catalogFor("forge");
        bool fabricHasSodium = false, forgeHasSodium = false, forgeHasEmbeddium = false;
        for (const auto& mod : fabric) {
            if (mod.slug == "sodium")
                fabricHasSodium = true;
        }
        for (const auto& mod : forge) {
            if (mod.slug == "sodium")
                forgeHasSodium = true;
            if (mod.slug == "embeddium")
                forgeHasEmbeddium = true;
        }
        QVERIFY(fabricHasSodium);
        QVERIFY(!forgeHasSodium);
        QVERIFY(forgeHasEmbeddium);
        QVERIFY(PerfModInjection::catalogFor("").isEmpty());
    }

    void parsesModrinthVersionList()
    {
        QJsonObject sha;
        sha["sha1"] = "abc123";
        QJsonObject primaryFile;
        primaryFile["url"] = "https://cdn.modrinth.com/data/sodium/1.jar";
        primaryFile["filename"] = "../../sodium-0.6.0.jar";
        primaryFile["primary"] = true;
        primaryFile["hashes"] = sha;
        QJsonArray files;
        files.append(primaryFile);
        QJsonObject version;
        version["name"] = "Sodium 0.6.0";
        version["version_number"] = "0.6.0";
        version["files"] = files;
        QJsonArray list;
        list.append(version);

        const auto parsed = PerfModInjection::parseModrinthVersions("sodium", QJsonDocument(list).toJson());
        QCOMPARE(parsed.version, QString("0.6.0"));
        QCOMPARE(parsed.fileName, QString("sodium-0.6.0.jar"));
        QCOMPARE(parsed.sha1, QString("abc123"));
        QVERIFY(parsed.downloadUrl.startsWith("https://"));

        const auto empty = PerfModInjection::parseModrinthVersions("sodium", "not json");
        QVERIFY(empty.version.isEmpty());
    }

    void manifestRoundTripAndRemove()
    {
        QTemporaryDir root;
        const QString mods = root.path() + "/minecraft/mods";
        QDir().mkpath(mods);
        for (const char* name : { "a.jar", "b.jar", "user.jar" }) {
            QFile file(QDir(mods).filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write("jar");
        }
        QVector<PerfModInstallEntry> entries = { { "a.jar", "sha1a", "sodium" }, { "b.jar", "sha1b", "lithium" } };
        QVERIFY(PerfModInjection::writeInstalled(root.path(), entries));
        const auto read = PerfModInjection::readInstalled(root.path());
        QCOMPARE(read.size(), 2);
        QCOMPARE(read[0].slug, QString("sodium"));

        QCOMPARE(PerfModInjection::removeInjected(root.path(), mods), 2);
        QVERIFY(!QFileInfo::exists(QDir(mods).filePath("a.jar")));
        QVERIFY(!QFileInfo::exists(QDir(mods).filePath("b.jar")));
        QVERIFY(QFileInfo::exists(QDir(mods).filePath("user.jar")));
        QCOMPARE(PerfModInjection::removeInjected(root.path(), mods), -1);
    }

    void sha1Verification()
    {
        QTemporaryDir root;
        const QString path = root.path() + "/file.jar";
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("hello");
        file.close();
        QVERIFY(PerfModInjection::verifySha1(path, "aaf4c61ddcc5e8a2dabede0f3b482cd9aea9434d"));
        QVERIFY(!PerfModInjection::verifySha1(path, "deadbeef"));
        QVERIFY(!PerfModInjection::verifySha1(path, ""));
        QVERIFY(!PerfModInjection::verifySha1(root.path() + "/missing", "abc"));
    }
};

QTEST_GUILESS_MAIN(PerfModInjectionTest)

#include "PerfModInjection_test.moc"
