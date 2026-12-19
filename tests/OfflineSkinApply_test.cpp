#include <QTest>

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>

#include <skins/OfflineSkinApply.h>

class OfflineSkinApplyTest : public QObject {
    Q_OBJECT
   private slots:
    void rejectsUnsafeUsernames()
    {
        QVERIFY(OfflineSkinApply::isSafeUsername("Player_1"));
        QVERIFY(!OfflineSkinApply::isSafeUsername("../evil"));
        QVERIFY(!OfflineSkinApply::isSafeUsername("a/b"));
        QVERIFY(!OfflineSkinApply::isSafeUsername(""));
    }

    void writesLocalSkinAndConfig()
    {
        QTemporaryDir root;
        QImage skin(64, 64, QImage::Format_ARGB32);
        skin.fill(Qt::red);
        QImage cape(64, 32, QImage::Format_ARGB32);
        cape.fill(Qt::blue);
        QString error;
        QVERIFY(OfflineSkinApply::writeCustomSkinLoader(root.path(), "Player", skin, cape, &error));
        QVERIFY(QFileInfo::exists(root.path() + "/CustomSkinLoader/LocalSkin/skins/Player.png"));
        QVERIFY(QFileInfo::exists(root.path() + "/CustomSkinLoader/LocalSkin/capes/Player.png"));
        QFile config(root.path() + "/CustomSkinLoader/CustomSkinLoader.json");
        QVERIFY(config.open(QIODevice::ReadOnly));
        const auto root_obj = QJsonDocument::fromJson(config.readAll()).object();
        const auto list = root_obj.value("loadlist").toArray();
        QVERIFY(!list.isEmpty());
        QCOMPARE(list.first().toObject().value("name").toString(), QString("LocalSkin"));

        QVERIFY(OfflineSkinApply::writeCustomSkinLoader(root.path(), "Player", skin, QImage(), &error));
        QVERIFY(!QFileInfo::exists(root.path() + "/CustomSkinLoader/LocalSkin/capes/Player.png"));
        config.close();
        QVERIFY(config.open(QIODevice::ReadOnly));
        const auto reloaded = QJsonDocument::fromJson(config.readAll()).object().value("loadlist").toArray();
        QCOMPARE(reloaded.size(), 1);
    }

    void keepsExistingConfigEntriesAndClears()
    {
        QTemporaryDir root;
        QDir().mkpath(root.path() + "/CustomSkinLoader");
        QJsonObject mojang;
        mojang["name"] = "Mojang";
        mojang["type"] = "MojangAPI";
        QJsonArray list;
        list.append(mojang);
        QJsonObject existing;
        existing["version"] = "15.0.0";
        existing["enable"] = true;
        existing["loadlist"] = list;
        QFile config(root.path() + "/CustomSkinLoader/CustomSkinLoader.json");
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write(QJsonDocument(existing).toJson());
        config.close();

        QImage skin(64, 64, QImage::Format_ARGB32);
        skin.fill(Qt::green);
        QString error;
        QVERIFY(OfflineSkinApply::writeCustomSkinLoader(root.path(), "Alex", skin, QImage(), &error));
        QVERIFY(config.open(QIODevice::ReadOnly));
        const auto withLocal = QJsonDocument::fromJson(config.readAll()).object().value("loadlist").toArray();
        config.close();
        QCOMPARE(withLocal.size(), 2);
        QCOMPARE(withLocal.at(0).toObject().value("name").toString(), QString("LocalSkin"));
        QCOMPARE(withLocal.at(1).toObject().value("name").toString(), QString("Mojang"));

        QVERIFY(OfflineSkinApply::clearCustomSkinLoader(root.path(), "Alex", &error));
        QVERIFY(!QFileInfo::exists(root.path() + "/CustomSkinLoader/LocalSkin/skins/Alex.png"));
        QVERIFY(config.open(QIODevice::ReadOnly));
        const auto cleared = QJsonDocument::fromJson(config.readAll()).object().value("loadlist").toArray();
        QCOMPARE(cleared.size(), 1);
        QCOMPARE(cleared.at(0).toObject().value("name").toString(), QString("Mojang"));
    }
};

QTEST_GUILESS_MAIN(OfflineSkinApplyTest)

#include "OfflineSkinApply_test.moc"
