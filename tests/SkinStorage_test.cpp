#include <QImage>
#include <QTemporaryDir>
#include <QTest>

#include <skins/SkinStorage.h>

class SkinStorageTest : public QObject {
    Q_OBJECT
   private slots:
    void readsModernClassicAndSlim()
    {
        QImage classic(64, 64, QImage::Format_ARGB32);
        classic.fill(Qt::transparent);
        classic.setPixelColor(54, 20, Qt::red);  // classic arms are wider
        const auto info = SkinStorage::inspectSkin(classic);
        QVERIFY(info.valid);
        QVERIFY(!info.legacy);
        QVERIFY(!info.slim);

        QImage slim(64, 64, QImage::Format_ARGB32);
        slim.fill(Qt::transparent);  // this pixel stays empty for slim arms
        const auto slimInfo = SkinStorage::inspectSkin(slim);
        QVERIFY(slimInfo.valid);
        QVERIFY(slimInfo.slim);

        QImage legacy(64, 32, QImage::Format_ARGB32);
        legacy.fill(Qt::transparent);
        const auto legacyInfo = SkinStorage::inspectSkin(legacy);
        QVERIFY(legacyInfo.valid);
        QVERIFY(legacyInfo.legacy);
    }

    void hdSkinsAreScaled()
    {
        QImage hd(128, 128, QImage::Format_ARGB32);
        hd.fill(Qt::transparent);
        hd.setPixelColor(108, 40, Qt::red);  // 2x of (54, 20)
        const auto info = SkinStorage::inspectSkin(hd);
        QVERIFY(info.valid);
        QVERIFY(!info.slim);
    }

    void rejectsBadSizes()
    {
        QImage small(10, 10, QImage::Format_ARGB32);
        QVERIFY(!SkinStorage::inspectSkin(small).valid);
        QImage wrongRatio(64, 20, QImage::Format_ARGB32);
        QVERIFY(!SkinStorage::inspectSkin(wrongRatio).valid);
        QVERIFY(!SkinStorage::inspectSkin(QImage()).valid);
    }

    void saveAndLoadSkin()
    {
        QTemporaryDir dir;
        QImage skin(64, 64, QImage::Format_ARGB32);
        skin.fill(Qt::magenta);
        skin.setPixelColor(54, 20, Qt::red);

        QVERIFY(SkinStorage::saveSkin(dir.path(), "remo", skin));
        const QImage loaded = SkinStorage::loadSkin(dir.path(), "remo");
        QCOMPARE(loaded.size(), skin.size());

        QVERIFY(!SkinStorage::saveSkin(dir.path(), "", skin));
        QImage bad(10, 10, QImage::Format_ARGB32);
        QVERIFY(!SkinStorage::saveSkin(dir.path(), "x", bad));
    }

    void capeRoundtrip()
    {
        QTemporaryDir dir;
        QImage cape(64, 32, QImage::Format_ARGB32);
        cape.fill(Qt::blue);
        QVERIFY(SkinStorage::isValidCape(cape));
        QVERIFY(!SkinStorage::isValidCape(QImage(64, 64, QImage::Format_ARGB32)));

        QVERIFY(SkinStorage::saveCape(dir.path(), "remo", cape));
        QCOMPARE(SkinStorage::loadCape(dir.path(), "remo").size(), cape.size());
    }
};

QTEST_GUILESS_MAIN(SkinStorageTest)

#include "SkinStorage_test.moc"
