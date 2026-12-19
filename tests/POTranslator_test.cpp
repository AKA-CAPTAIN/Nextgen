#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include <translations/POTranslator.h>

class POTranslatorTest : public QObject {
    Q_OBJECT
   private slots:
    void translatesFromPo()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("test.po");
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("msgid \"\"\n"
                   "msgstr \"\"\n"
                   "\n"
                   "msgid \"Settings\"\n"
                   "msgstr \"الإعدادات\"\n"
                   "\n"
                   "msgid \"Play\"\n"
                   "msgstr \"العب\"\n");
        file.close();

        POTranslator translator(path);
        QVERIFY(!translator.isEmpty());
        QCOMPARE(translator.translate("", "Settings", nullptr, -1), QString("الإعدادات"));
        QCOMPARE(translator.translate("", "Play", nullptr, -1), QString("العب"));
        QCOMPARE(translator.translate("", "Unknown", nullptr, -1), QString());
    }

    void bundledIraqiFileLoads()
    {
        Q_INIT_RESOURCE(local);
        POTranslator translator(":/translations/local/ar_IQ.po");
        QVERIFY(!translator.isEmpty());
        QCOMPARE(translator.translate("", "Settings", nullptr, -1), QString("الإعدادات"));
    }

    void missingFileIsEmpty()
    {
        POTranslator translator("/nonexistent/file.po");
        QVERIFY(translator.isEmpty());
    }
};

QTEST_GUILESS_MAIN(POTranslatorTest)

#include "POTranslator_test.moc"
