#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include <modplatform/PackUpgradeApply.h>
#include <modplatform/PackUpgradeResolver.h>

class PackUpgradeApplyTest : public QObject {
    Q_OBJECT
   private slots:
    void changesDownloadsAndDisables()
    {
        QTemporaryDir root;
        write(root.path(), "instance.cfg", "[General]\nname=Test\n");
        write(root.path(), "minecraft/mods/a.jar", "old-a");
        write(root.path(), "minecraft/mods/b.jar", "old-b");
        write(root.path(), "minecraft/mods/c.jar", "old-c");
        write(root.path(), "minecraft/mods/keep.jar", "keep-me");

        QVector<PackPlanItem> plan = {
            change("a.jar", "a-2.jar"),
            item(PackPlanItem::Action::Disable, "b.jar"),
            item(PackPlanItem::Action::Missing, "c.jar"),
            item(PackPlanItem::Action::Keep, "keep.jar"),
        };

        const auto result =
            PackUpgradeApply::apply(root.path(), modsDir(root.path()), plan, PackUpgradeApply::MissingPolicy::RemoveOld, fetcher);
        QVERIFY2(result.ok, qPrintable(result.error));
        QVERIFY(!result.snapshotDir.isEmpty());
        QCOMPARE(result.changed, 1);
        QCOMPARE(result.disabled, 1);
        QCOMPARE(result.removed, 1);

        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/a.jar"));
        QCOMPARE(read(root.path(), "minecraft/mods/a-2.jar"), QByteArray("new-a.jsp"));
        QCOMPARE(read(root.path(), "minecraft/mods/b.jar.disabled"), QByteArray("old-b"));
        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/c.jar"));
        QCOMPARE(read(root.path(), "minecraft/mods/keep.jar"), QByteArray("keep-me"));

        QVERIFY(QFileInfo::exists(result.snapshotDir + "/minecraft/mods/a.jar"));
        QCOMPARE(read(result.snapshotDir, "minecraft/mods/a.jar"), QByteArray("old-a"));
    }

    void missingCanBeKeptDisabled()
    {
        QTemporaryDir root;
        write(root.path(), "minecraft/mods/c.jar", "old-c");
        const QVector<PackPlanItem> plan = { item(PackPlanItem::Action::Missing, "c.jar") };

        const auto result =
            PackUpgradeApply::apply(root.path(), modsDir(root.path()), plan, PackUpgradeApply::MissingPolicy::DisableOld, fetcher);
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(result.disabled, 1);
        QCOMPARE(read(root.path(), "minecraft/mods/c.jar.disabled"), QByteArray("old-c"));
        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/c.jar"));
    }

    void failedDownloadRestoresTheOldState()
    {
        QTemporaryDir root;
        write(root.path(), "instance.cfg", "[General]\nname=Test\n");
        write(root.path(), "minecraft/mods/a.jar", "old-a");
        write(root.path(), "minecraft/mods/b.jar", "old-b");
        const QVector<PackPlanItem> plan = {
            change("b.jar", "b-2.jar"),
            change("a.jar", "a-2.jar"),
        };

        const auto result = PackUpgradeApply::apply(root.path(), modsDir(root.path()), plan, PackUpgradeApply::MissingPolicy::RemoveOld,
                                                    [](const PackPlanItem& item, const QString& destination, QString& error) -> bool {
                                                        if (item.mod.file == "a.jar") {
                                                            QFile partial(destination);
                                                            if (partial.open(QIODevice::WriteOnly)) {
                                                                partial.write("partial");
                                                            }
                                                            error = "network went away";
                                                            return false;
                                                        }
                                                        return writeFile(destination, "new-b.jsp");
                                                    });
        QVERIFY(!result.ok);
        QVERIFY(result.rolledBack);
        QCOMPARE(result.error, QString("network went away"));

        QCOMPARE(read(root.path(), "minecraft/mods/a.jar"), QByteArray("old-a"));
        QCOMPARE(read(root.path(), "minecraft/mods/b.jar"), QByteArray("old-b"));
        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/a-2.jar"));
        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/b-2.jar"));
        QVERIFY(!QFileInfo::exists(modsDir(root.path()) + "/a-2.jar.nextgen-part"));
    }

    void remoteFileNameCannotEscapeTheModsFolder()
    {
        QTemporaryDir root;
        write(root.path(), "minecraft/mods/a.jar", "old-a");
        auto plan = QVector<PackPlanItem>{ change("a.jar", "../escape.jar") };

        const auto result =
            PackUpgradeApply::apply(root.path(), modsDir(root.path()), plan, PackUpgradeApply::MissingPolicy::RemoveOld, fetcher);
        QVERIFY2(result.ok, qPrintable(result.error));
        QVERIFY(!QFileInfo::exists(QDir(root.path()).filePath("escape.jar")));
        QVERIFY(QFileInfo::exists(modsDir(root.path()) + "/escape.jar"));
    }

    void replacingAFileInPlaceWorks()
    {
        QTemporaryDir root;
        write(root.path(), "minecraft/mods/a.jar", "old-a");
        const QVector<PackPlanItem> plan = { change("a.jar", "a.jar") };

        const auto result =
            PackUpgradeApply::apply(root.path(), modsDir(root.path()), plan, PackUpgradeApply::MissingPolicy::RemoveOld, fetcher);
        QVERIFY2(result.ok, qPrintable(result.error));
        QCOMPARE(read(root.path(), "minecraft/mods/a.jar"), QByteArray("new-a.jsp"));
    }

    void emptyPlanIsANoOp()
    {
        QTemporaryDir root;
        const auto result = PackUpgradeApply::apply(root.path(), modsDir(root.path()), {}, PackUpgradeApply::MissingPolicy::RemoveOld, {});
        QVERIFY(result.ok);
        QVERIFY(result.snapshotDir.isEmpty());
    }

    void parsesModrinthVersionResponse()
    {
        QJsonObject hashes{ { "sha1", "abc123" }, { "sha512", "def" } };
        QJsonObject file{ { "url", "https://cdn.modrinth.com/sodium-0.6.0.jar" },
                          { "filename", "sodium-0.6.0.jar" },
                          { "primary", true },
                          { "hashes", hashes } };
        QJsonObject version{ { "project_id", "AANobbMI" },
                             { "id", "version-id" },
                             { "date_published", "2026-01-01T00:00:00Z" },
                             { "game_versions", QJsonArray{ "1.21" } },
                             { "loaders", QJsonArray{ "fabric" } },
                             { "name", "Sodium 0.6.0" },
                             { "version_number", "0.6.0" },
                             { "version_type", "release" },
                             { "files", QJsonArray{ file } } };
        const QJsonObject root{ { "abc123", version }, { "empty", QJsonObject{} } };
        const QByteArray json = QJsonDocument(root).toJson();
        const auto parsed = PackUpgradeResolver::parseModrinthResponse(json, "fabric");
        QCOMPARE(parsed.size(), 1);
        QVERIFY(parsed.contains("abc123"));
        const auto resolved = parsed.value("abc123");
        QCOMPARE(resolved.version, QString("0.6.0"));
        QCOMPARE(resolved.file, QString("sodium-0.6.0.jar"));
        QCOMPARE(resolved.downloadUrl, QString("https://cdn.modrinth.com/sodium-0.6.0.jar"));
        QCOMPARE(resolved.hash, QString("abc123"));
        QCOMPARE(resolved.hashType, QString("sha1"));

        QVERIFY(PackUpgradeResolver::parseModrinthResponse("not json", "fabric").isEmpty());
    }

   private:
    static QString modsDir(const QString& root) { return QDir(root).filePath("minecraft/mods"); }

    static PackPlanItem item(PackPlanItem::Action action, const QString& file)
    {
        PackPlanItem plan;
        plan.action = action;
        plan.mod.modId = file;
        plan.mod.name = file;
        plan.mod.file = file;
        return plan;
    }

    static PackPlanItem change(const QString& file, const QString& newFile)
    {
        auto plan = item(PackPlanItem::Action::Change, file);
        plan.newFile = newFile;
        plan.newVersion = "2.0";
        plan.downloadUrl = "https://example.invalid/" + newFile;
        return plan;
    }

    static bool writeFile(const QString& path, const QByteArray& data)
    {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            return false;
        }
        return file.write(data) == data.size();
    }

    static bool fetcher(const PackPlanItem&, const QString& destination, QString&) { return writeFile(destination, "new-a.jsp"); }

    static void write(const QString& root, const QString& relative, const QByteArray& data)
    {
        const QString path = QDir(root).filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QVERIFY(writeFile(path, data));
    }

    static QByteArray read(const QString& root, const QString& relative)
    {
        QFile file(QDir(root).filePath(relative));
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }
        return file.readAll();
    }
};

QTEST_GUILESS_MAIN(PackUpgradeApplyTest)

#include "PackUpgradeApply_test.moc"
