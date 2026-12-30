#include "EditHistory.h"
#include "GcsCore.h"
#include "MapProjection.h"
#include "MissionModel.h"

#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <memory>

Q_IMPORT_QML_PLUGIN(MiniGcsPlugin)

class TestUi : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void markersFollowTheMap();
    void dragIsOneStep();
    void clickDoesNotMoveAWaypoint();
    void undoButtonsAndKeys();
    void deleteOnTheMapCanBeUndone();

private:
    QPoint onMap(double latitude, double longitude) const;
    QPoint onMap(const MissionModel::Waypoint &waypoint) const { return onMap(waypoint.latitude, waypoint.longitude); }
    QPoint centerOf(const QQuickItem *item) const;
    void drag(QPoint from, QPoint by);
    void press(QKeySequence::StandardKey key) { QTest::keySequence(m_window, QKeySequence(key)); }

    std::unique_ptr<GcsCore> m_core;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QQuickWindow *m_window = nullptr;
    MapProjection *m_projection = nullptr;
    QQuickItem *m_map = nullptr;
};

void TestUi::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Material"));
}

void TestUi::init()
{
    cleanup();

    LinkConfig config;
    config.bindAddress = QHostAddress(QHostAddress::LocalHost);
    config.port = 0;
    m_core = std::make_unique<GcsCore>(config);
    m_engine = std::make_unique<QQmlApplicationEngine>();
    m_engine->loadFromModule("MiniGcs", "Main");
    QVERIFY(!m_engine->rootObjects().isEmpty());

    m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
    m_projection = m_window->findChild<MapProjection *>();
    m_map = qobject_cast<QQuickItem *>(m_projection->parent());
    m_window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_window));
}

void TestUi::cleanup()
{
    m_engine.reset();
    m_core.reset();
}

QPoint TestUi::onMap(double latitude, double longitude) const
{
    return m_map->mapToScene(m_projection->toScreen(latitude, longitude)).toPoint();
}

QPoint TestUi::centerOf(const QQuickItem *item) const
{
    return item->mapToScene({item->width() / 2, item->height() / 2}).toPoint();
}

void TestUi::drag(QPoint from, QPoint by)
{
    QTest::mousePress(m_window, Qt::LeftButton, {}, from);
    for (int i = 1; i <= 10; ++i)
        QTest::mouseMove(m_window, from + by * i / 10);
    QTest::mouseRelease(m_window, Qt::LeftButton, {}, from + by);
}

void TestUi::markersFollowTheMap()
{
    const double latitude = 39.9215;
    const double longitude = 32.8535;
    m_core->mission()->append(latitude, longitude);
    const QPoint before = onMap(latitude, longitude);

    drag(m_map->mapToScene({200, 600}).toPoint(), {100, -80});
    const QPoint after = onMap(latitude, longitude);
    QCOMPARE(after, before + QPoint(100, -80));

    // A right click deletes the waypoint under it, so it tells where the marker really is.
    QTest::mouseClick(m_window, Qt::RightButton, {}, before);
    QTest::qWait(50);
    QCOMPARE(m_core->mission()->count(), 1);
    QTest::mouseClick(m_window, Qt::RightButton, {}, after);
    QTRY_COMPARE(m_core->mission()->count(), 0);
}

void TestUi::dragIsOneStep()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    const MissionModel::Waypoint before = mission->waypoints().first();
    const QPoint start = onMap(before);

    drag(start, {60, 40});
    const MissionModel::Waypoint after = mission->waypoints().first();
    QCOMPARE(onMap(after), start + QPoint(60, 40));
    QCOMPARE(m_core->history()->count(), 2);

    m_core->history()->undo();
    QVERIFY(mission->waypoints().first() == before);
    m_core->history()->redo();
    QVERIFY(mission->waypoints().first() == after);
}

void TestUi::clickDoesNotMoveAWaypoint()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    const MissionModel::Waypoint before = mission->waypoints().first();

    drag(onMap(before) + QPoint(9, 0), {2, 2});
    QVERIFY(mission->waypoints().first() == before);
    QCOMPARE(m_core->history()->count(), 1);
}

void TestUi::undoButtonsAndKeys()
{
    const auto *undo = m_window->findChild<QQuickItem *>(QStringLiteral("undoButton"));
    const auto *redo = m_window->findChild<QQuickItem *>(QStringLiteral("redoButton"));
    QVERIFY(undo && redo);
    QVERIFY(!undo->isEnabled() && !redo->isEnabled());

    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    mission->append(39.9200, 32.8550);
    QVERIFY(undo->isEnabled() && !redo->isEnabled());

    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(undo));
    QCOMPARE(mission->count(), 1);
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(redo));
    QCOMPARE(mission->count(), 2);

    press(QKeySequence::Undo);
    press(QKeySequence::Undo);
    QCOMPARE(mission->count(), 0);
    QVERIFY(!undo->isEnabled());
    press(QKeySequence::Redo);
    QCOMPARE(mission->count(), 1);
}

void TestUi::deleteOnTheMapCanBeUndone()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    mission->append(39.9200, 32.8550);
    const QList<MissionModel::Waypoint> before = mission->waypoints();

    QTest::mouseClick(m_window, Qt::RightButton, {}, onMap(before.first()));
    QTRY_COMPARE(mission->count(), 1);
    press(QKeySequence::Undo);
    QVERIFY(mission->waypoints() == before);
}

QTEST_MAIN(TestUi)
#include "tst_ui.moc"
