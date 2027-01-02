#include "Language.h"

#include <QTest>

class TestLanguage : public QObject
{
    Q_OBJECT

private slots:
    void firstStartFollowsTheSystem_data();
    void firstStartFollowsTheSystem();
};

void TestLanguage::firstStartFollowsTheSystem_data()
{
    QTest::addColumn<QStringList>("system");
    QTest::addColumn<QString>("code");

    QTest::newRow("English") << QStringList{"en-US", "en"} << QStringLiteral("en");
    QTest::newRow("Turkish") << QStringList{"tr-TR", "tr", "en-US"} << QStringLiteral("tr");
    QTest::newRow("English in Turkey") << QStringList{"en-TR", "tr-TR"} << QStringLiteral("en");
    QTest::newRow("Turkish after German") << QStringList{"de-DE", "tr-TR"} << QStringLiteral("tr");
    QTest::newRow("German") << QStringList{"de-DE"} << QStringLiteral("en");
    QTest::newRow("unknown") << QStringList{} << QStringLiteral("en");
}

void TestLanguage::firstStartFollowsTheSystem()
{
    QFETCH(QStringList, system);
    QTEST(Language(system).code(), "code");
}

QTEST_GUILESS_MAIN(TestLanguage)
#include "tst_language.moc"
