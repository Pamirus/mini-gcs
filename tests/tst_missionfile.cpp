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
    void loadsWhatWasSaved();
    void reportsPathsThatDoNotWork();
    void rejectsForeignFiles();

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

void TestMissionFile::loadsWhatWasSaved()
{
    // Not every number has a short decimal form. A lost digit would show the mission as changed.
    MissionPlan plan = m_plan;
    plan.waypoints.append({39.0 + 1.0 / 3.0, 32.0 + 1.0 / 7.0, 50.1});
    plan.geofence.append({-1e-13, 179.99999999999997});

    for (const MissionPlan &saved : {plan, MissionPlan()}) {
        QString error;
        QVERIFY2(MissionFile::save(path(), saved, &error), qPrintable(error));
        const std::optional<MissionPlan> loaded = MissionFile::load(path(), &error);
        QVERIFY2(loaded, qPrintable(error));
        QVERIFY(*loaded == saved);
    }
}

void TestMissionFile::reportsPathsThatDoNotWork()
{
    QString error;
    QVERIFY(!MissionFile::save(path(QStringLiteral("no/such/folder.mission")), m_plan, &error));
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!MissionFile::load(path(QStringLiteral("missing.mission")), &error));
    QVERIFY(!error.isEmpty());
}

void TestMissionFile::rejectsForeignFiles()
{
    QFile file(path());
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(R"({"name": "something else", "waypoints": []})");
    file.close();

    QString error;
    QVERIFY(!MissionFile::load(path(), &error));
    QCOMPARE(error, QStringLiteral("not a mini-gcs mission"));
}

QTEST_GUILESS_MAIN(TestMissionFile)
#include "tst_missionfile.moc"
