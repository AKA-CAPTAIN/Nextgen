#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <modplatform/PackRollback.h>

class PackRollbackTest : public QObject {
    Q_OBJECT
   private slots:
    void snapshotAndRestore()
    {
        QTemporaryDir root;
        write(root.path(), "instance.cfg", "[General]\nname=Test\n");
        write(root.path(), "minecraft/mods/a.jar", "jar-a");
        write(root.path(), "minecraft/config/x.cfg", "x=1");
        write(root.path(), "minecraft/unrelated.txt", "not included");

        const QString snapshot = PackRollback::createSnapshot(root.path(), "upgrade");
        QVERIFY(!snapshot.isEmpty());
        QVERIFY(QFileInfo::exists(snapshot + "/minecraft/mods/a.jar"));
        QVERIFY(QFileInfo::exists(snapshot + "/manifest.json"));
        QVERIFY(!QFileInfo::exists(snapshot + "/minecraft/unrelated.txt"));

        // break the instance after the snapshot
        write(root.path(), "minecraft/mods/a.jar", "BROKEN");
        write(root.path(), "minecraft/mods/new-after-snapshot.jar", "extra");
        QFile::remove(root.path() + "/minecraft/config/x.cfg");

        const int restored = PackRollback::restoreSnapshot(root.path(), snapshot);
        QCOMPARE(restored, 3);
        QCOMPARE(read(root.path(), "minecraft/mods/a.jar"), QByteArray("jar-a"));
        QCOMPARE(read(root.path(), "minecraft/config/x.cfg"), QByteArray("x=1"));
        QVERIFY(!QFileInfo::exists(root.path() + "/minecraft/mods/new-after-snapshot.jar"));
        QVERIFY(QFileInfo::exists(root.path() + "/minecraft/unrelated.txt"));
    }

    void snapshotsAreListedNewestFirst()
    {
        QTemporaryDir root;
        write(root.path(), "minecraft/mods/a.jar", "jar");
        const QString first = PackRollback::createSnapshot(root.path(), "first");
        QVERIFY(!first.isEmpty());
        // make sure the timestamp differs
        QThread::msleep(1100);
        const QString second = PackRollback::createSnapshot(root.path(), "second");
        QVERIFY(!second.isEmpty());

        const auto list = PackRollback::listSnapshots(root.path());
        QCOMPARE(list.size(), 2);
        QCOMPARE(list[0], second);
        QCOMPARE(list[1], first);
    }

    void emptyInstanceGivesNoSnapshot()
    {
        QTemporaryDir root;
        QVERIFY(PackRollback::createSnapshot(root.path(), "x").isEmpty());
        QVERIFY(PackRollback::listSnapshots(root.path()).isEmpty());
    }

    void restoreOfGarbageFails()
    {
        QTemporaryDir root;
        QCOMPARE(PackRollback::restoreSnapshot(root.path(), root.path() + "/nope"), -1);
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

    static QByteArray read(const QString& root, const QString& relative)
    {
        QFile file(QDir(root).filePath(relative));
        if (!file.open(QIODevice::ReadOnly)) {
            return {};
        }
        return file.readAll();
    }
};

QTEST_GUILESS_MAIN(PackRollbackTest)

#include "PackRollback_test.moc"
