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
    void saysWhatIsWrong_data();
    void saysWhatIsWrong();

private:
    QString path(const QString &name = QStringLiteral("field.mission")) const { return m_dir.filePath(name); }
    QString errorFor(const QByteArray &content) const;

    const MissionPlan m_plan{
        {{39.9215, 32.8535, 50}, {39.92, 32.855, 72.5}},
        {{39.9, 32.8}, {39.9, 32.9}, {40, 32.9}},
        {{-90, -180}, {-90, 180}, {90, 180}, {90, -180}},
    };
    QTemporaryDir m_dir;
};

QString TestMissionFile::errorFor(const QByteArray &content) const
{
    QFile file(path());
    if (!file.open(QIODevice::WriteOnly))
        qFatal("cannot write the test file");
    file.write(content);
    file.close();

    QString error;
    return MissionFile::load(path(), &error) ? QString() : error;
}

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
    QCOMPARE(errorFor(R"({"name": "something else", "waypoints": []})"), QStringLiteral("not a mini-gcs mission"));
    QVERIFY(errorFor("\x89PNG\r\n").startsWith(QStringLiteral("not a valid mission file, line 1")));
    QVERIFY(errorFor("").startsWith(QStringLiteral("not a valid mission file, line 1")));
    QCOMPARE(errorFor(QByteArray(20'000'000, ' ')), QStringLiteral("too large for a mission file"));
}

// Every row is a mistake that is easy to make in a text editor.
void TestMissionFile::saysWhatIsWrong_data()
{
    QTest::addColumn<QString>("before");
    QTest::addColumn<QString>("after");
    QTest::addColumn<QString>("message");

    QTest::newRow("missing comma") << "39.92," << "39.92" << "not a valid mission file, line 45: ";
    QTest::newRow("newer version") << "\"version\": 1" << "\"version\": 2" << "saved by a newer version of mini-gcs";
    QTest::newRow("missing list") << "geofence" << "fence" << "the list \"geofence\" is missing";
    QTest::newRow("impossible latitude") << "39.92," << "399.2," << "waypoint 2 has no valid position";
    QTest::newRow("altitude as text") << "72.5" << "\"72.5\"" << "waypoint 2 needs an altitude from 5 to 300 m";
    QTest::newRow("too high") << "72.5" << "725" << "waypoint 2 needs an altitude from 5 to 300 m";
    QTest::newRow("missing number") << "\"longitude\": 32.9" << "\"x\": 0" << "survey corner 2 has no valid position";
    QTest::newRow("impossible corner") << "-90," << "-91," << "fence corner 1 has no valid position";
}

void TestMissionFile::saysWhatIsWrong()
{
    QFETCH(const QString, before);
    QFETCH(const QString, after);
    QFETCH(const QString, message);

    QVERIFY(MissionFile::save(path(), m_plan));
    QFile file(path());
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QString content = QString::fromUtf8(file.readAll());
    file.close();
    QVERIFY(content.contains(before));

    const QString error = errorFor(QString(content).replace(before, after).toUtf8());
    QVERIFY2(error.startsWith(message), qPrintable(error));
}

QTEST_GUILESS_MAIN(TestMissionFile)
#include "tst_missionfile.moc"
