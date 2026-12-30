#include "GcsCore.h"
#include "MapProjection.h"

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

private:
    QPoint onMap(double latitude, double longitude) const;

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

void TestUi::markersFollowTheMap()
{
    const double latitude = 39.9215;
    const double longitude = 32.8535;
    m_core->mission()->append(latitude, longitude);
    const QPoint before = onMap(latitude, longitude);

    const QPoint start = m_map->mapToScene({200, 600}).toPoint();
    QTest::mousePress(m_window, Qt::LeftButton, {}, start);
    for (int i = 1; i <= 10; ++i)
        QTest::mouseMove(m_window, start + QPoint(10, -8) * i);
    QTest::mouseRelease(m_window, Qt::LeftButton, {}, start + QPoint(100, -80));
    const QPoint after = onMap(latitude, longitude);
    QCOMPARE(after, before + QPoint(100, -80));

    // A right click deletes the waypoint under it, so it tells where the marker really is.
    QTest::mouseClick(m_window, Qt::RightButton, {}, before);
    QTest::qWait(50);
    QCOMPARE(m_core->mission()->count(), 1);
    QTest::mouseClick(m_window, Qt::RightButton, {}, after);
    QTRY_COMPARE(m_core->mission()->count(), 0);
}

QTEST_MAIN(TestUi)
#include "tst_ui.moc"
