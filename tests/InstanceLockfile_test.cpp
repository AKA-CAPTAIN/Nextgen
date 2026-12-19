#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <instancetransfer/InstanceLockfile.h>

class InstanceLockfileTest : public QObject {
    Q_OBJECT
   private slots:
    void lockfileCapturesVersionsAndHashes()
    {
        QTemporaryDir root;
        write(root.path(), "mmc-pack.json",
              R"({"components":[{"uid":"net.minecraft","version":"1.21.11"},{"uid":"net.fabricmc.fabric-loader","version":"0.16.9"}]})");
        write(root.path(), "minecraft/mods/a.jar", "aaa");
        write(root.path(), "minecraft/mods/b.jar", "bbb");

        const auto lock = InstanceLockfileIO::create(root.path());
        QCOMPARE(lock.minecraft, QString("1.21.11"));
        QCOMPARE(lock.loader, QString("fabric"));
        QCOMPARE(lock.loaderVersion, QString("0.16.9"));
        QCOMPARE(lock.mods.size(), 2);
        QVERIFY(!lock.mods[0].sha256.isEmpty());
        QVERIFY(lock.mods[0].sha256 != lock.mods[1].sha256);
    }

    void jsonRoundtrip()
    {
        InstanceLockfile lock;
        lock.minecraft = "1.21.11";
        lock.loader = "fabric";
        lock.loaderVersion = "0.16.9";
        lock.mods.append({ "a.jar", "sodium", "0.6.0", "abcd" });

        const auto parsed = InstanceLockfileIO::fromJson(InstanceLockfileIO::toJson(lock));
        QCOMPARE(parsed.minecraft, lock.minecraft);
        QCOMPARE(parsed.loader, lock.loader);
        QCOMPARE(parsed.mods.size(), 1);
        QCOMPARE(parsed.mods[0].id, QString("sodium"));
        QCOMPARE(parsed.mods[0].sha256, QString("abcd"));
    }

    void compareDetectsChanges()
    {
        QTemporaryDir root;
        write(root.path(), "mmc-pack.json", R"({"components":[{"uid":"net.minecraft","version":"1.21.11"}]})");
        write(root.path(), "minecraft/mods/a.jar", "aaa");
        write(root.path(), "minecraft/mods/b.jar", "bbb");
        const auto lock = InstanceLockfileIO::create(root.path());

        write(root.path(), "minecraft/mods/b.jar", "CHANGED");
        QFile::remove(QDir(root.path()).filePath("minecraft/mods/a.jar"));
        write(root.path(), "minecraft/mods/c.jar", "ccc");

        const auto diff = InstanceLockfileIO::compare(root.path(), lock);
        QCOMPARE(diff.missing, QStringList{ "a.jar" });
        QCOMPARE(diff.changed, QStringList{ "b.jar" });
        QCOMPARE(diff.extra, QStringList{ "c.jar" });
    }

    void writeAndReadLockfile()
    {
        QTemporaryDir root;
        write(root.path(), "mmc-pack.json", R"({"components":[{"uid":"net.minecraft","version":"1.21.11"}]})");
        write(root.path(), "minecraft/mods/a.jar", "aaa");
        const auto lock = InstanceLockfileIO::create(root.path());
        QVERIFY(InstanceLockfileIO::write(root.path(), lock));
        const auto readBack = InstanceLockfileIO::read(root.path());
        QCOMPARE(readBack.minecraft, lock.minecraft);
        QCOMPARE(readBack.mods.size(), 1);
    }

    void anonymizeRemovesPersonalData()
    {
        const QString log =
            "user zulfiqar at /home/zulfiqar/x: uuid 12345678-1234-1234-1234-123456789abc from 192.168.1.5 mail me@example.com";
        const QString out = InstanceLockfileIO::anonymizeLog(log, "zulfiqar", "/home/zulfiqar");
        QVERIFY(!out.contains("zulfiqar"));
        QVERIFY(!out.contains("192.168.1.5"));
        QVERIFY(!out.contains("me@example.com"));
        QVERIFY(out.contains("<uuid>"));
        QVERIFY(out.contains("<ip>"));
        QVERIFY(out.contains("~/x"));
    }

   private:
    static void write(const QString& root, const QString& relative, const QByteArray& data)
    {
        const QString path = QDir(root).filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(data);
    }
};

QTEST_GUILESS_MAIN(InstanceLockfileTest)

#include "InstanceLockfile_test.moc"
