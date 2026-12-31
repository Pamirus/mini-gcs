#include "MissionFile.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

class TestMissionFile : public QObject
{
    Q_OBJECT

private slots:
    void writesReadableJson();
    void reportsAFolderThatDoesNotExist();

private:
    QString path(const QString &name = QStringLiteral("field.mission")) const { return m_dir.filePath(name); }

    const MissionPlan m_plan{
        {{39.9215, 32.8535, 50}, {39.92, 32.855, 72.5}},
        {{39.9, 32.8}, {39.9, 32.9}, {40, 32.9}},
        {{-90, -180}, {-90, 180}, {90, 180}, {90, -180}},
    };
    QTemporaryDir m_dir;
};

void TestMissionFile::writesReadableJson()
{
    QString error;
    QVERIFY2(MissionFile::save(path(), m_plan, &error), qPrintable(error));

    QFile file(path());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    QCOMPARE(json["format"].toString(), QStringLiteral("mini-gcs mission"));
    QCOMPARE(json["version"].toInt(), 1);
    QCOMPARE(json["waypoints"].toArray().size(), 2);
    QCOMPARE(json["waypoints"][1]["altitude"].toDouble(), 72.5);
    QCOMPARE(json["surveyArea"][2]["latitude"].toDouble(), 40.0);
    QCOMPARE(json["geofence"][3]["longitude"].toDouble(), -180.0);
}

void TestMissionFile::reportsAFolderThatDoesNotExist()
{
    QString error;
    QVERIFY(!MissionFile::save(path(QStringLiteral("no/such/folder.mission")), m_plan, &error));
    QVERIFY(!error.isEmpty());
}

QTEST_GUILESS_MAIN(TestMissionFile)
#include "tst_missionfile.moc"
