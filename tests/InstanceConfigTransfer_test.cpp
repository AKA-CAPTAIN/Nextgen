#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <instancetransfer/InstanceConfigTransfer.h>

class InstanceConfigTransferTest : public QObject {
    Q_OBJECT
   private slots:
    void planListsSelectedFiles()
    {
        QTemporaryDir source;
        QTemporaryDir target;
        write(source.path(), "options.txt", "fov:70");
        write(source.path(), "config/mod.cfg", "x=1");
        write(source.path(), "resourcepacks/pack.zip", "zip");
        write(source.path(), "servers.dat", "srv");

        ConfigTransferOptions options;  // options + configs + servers by default
        const auto plan = InstanceConfigTransfer::plan(source.path(), target.path(), options);
        QVERIFY(plan.toCopy.contains("options.txt"));
        QVERIFY(plan.toCopy.contains("config/mod.cfg"));
        QVERIFY(plan.toCopy.contains("servers.dat"));
        QVERIFY(!plan.toCopy.contains("resourcepacks/pack.zip"));
        QVERIFY(plan.conflicts.isEmpty());
    }

    void conflictsAreReported()
    {
        QTemporaryDir source;
        QTemporaryDir target;
        write(source.path(), "options.txt", "new");
        write(target.path(), "options.txt", "old");

        const auto plan = InstanceConfigTransfer::plan(source.path(), target.path(), ConfigTransferOptions{});
        QCOMPARE(plan.conflicts, QStringList{ "options.txt" });
    }

    void executeCopiesAndBacksUp()
    {
        QTemporaryDir source;
        QTemporaryDir target;
        QTemporaryDir backup;
        write(source.path(), "options.txt", "new");
        write(source.path(), "config/mod.cfg", "cfg");
        write(target.path(), "options.txt", "old");

        ConfigTransferOptions options;
        const auto copied = InstanceConfigTransfer::execute(source.path(), target.path(), options, backup.path());
        QCOMPARE(copied, (QStringList{ "config/mod.cfg", "options.txt" }));
        QCOMPARE(read(target.path(), "options.txt"), QByteArray("new"));
        QCOMPARE(read(target.path(), "config/mod.cfg"), QByteArray("cfg"));
        QCOMPARE(read(backup.path(), "options.txt"), QByteArray("old"));
    }

    void noOverwriteSkipsConflicts()
    {
        QTemporaryDir source;
        QTemporaryDir target;
        write(source.path(), "options.txt", "new");
        write(target.path(), "options.txt", "old");

        ConfigTransferOptions options;
        options.overwrite = false;
        const auto copied = InstanceConfigTransfer::execute(source.path(), target.path(), options, QString());
        QVERIFY(copied.isEmpty());
        QCOMPARE(read(target.path(), "options.txt"), QByteArray("old"));
    }

    void missingDirectoriesAreHarmless()
    {
        const auto plan = InstanceConfigTransfer::plan("/nonexistent/one", "/nonexistent/two", ConfigTransferOptions{});
        QVERIFY(plan.toCopy.isEmpty());
        QVERIFY(plan.conflicts.isEmpty());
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

QTEST_GUILESS_MAIN(InstanceConfigTransferTest)

#include "InstanceConfigTransfer_test.moc"
