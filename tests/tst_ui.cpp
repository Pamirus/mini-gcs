#include "EditHistory.h"
#include "GcsCore.h"
#include "Language.h"
#include "MapProjection.h"
#include "MissionFile.h"
#include "MissionModel.h"
#include "TelemetryRecorder.h"
#include "TelemetryReplayer.h"

#include <QAccessible>
#include <QDataStream>
#include <QFileInfo>
#include <QMimeData>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QtQml/QQmlExtensionPlugin>

#include <functional>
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
    void clickOnALegAddsAWaypointThere();
    void clickOnTheMapSelectsAWaypoint();
    void clickDoesNotMoveAWaypoint();
    void keysPressTheButtonsOnTheMap();
    void arrowKeysMoveTheSelectedWaypoint();
    void clickOnTheMapTakesTheKeyboard();
    void keysSelectAndDeleteAWaypoint();
    void listOfShortcuts();
    void buttonsAreAboveTheMarkers();
    void undoButtonsAndKeys();
    void deleteOnTheMapCanBeUndone();
    void heldAltitudeButtonIsOneStep();
    void undoKeysInTheAltitudeField();
    void saveAndOpenAFile();
    void openedMissionIsVisible();
    void dropAFile();
    void clickInTheListSelectsAWaypoint();
    void pickedWaypointComesIntoSight();
    void dragARowInTheList();
    void listScrollsUnderTheHeldRow();
    void tabWalksOverTheMap();
    void screenReaderPressesTheButtonsOnTheMap();
    void screenReaderChangesAnAltitude();
    void screenReaderOpensATab();
    void everyControlHasANameOfItsOwn();
    void keysAndScreenReaderMoveTheReplay();
    void screenReaderReadsTheTelemetry();
    void screenReaderSaysNewMessages();
    void commandsFollowTheFlightMode();
    void smallScreenOpensAMaximizedWindow();
    void commandsFitIntoASmallWindow();
    void tabReachesEverythingInASmallWindow();
    void wheelScrollsALowPanel();
    void replayFitsIntoASmallWindow();
    void surveySettingsComeWithTheArea();
    void hintsDoNotCoverTheCoordinates();

private:
    void openALog();
    void drawEverything();
    void setFlightMode(proto::FlightMode mode, bool armed);
    void waitForFrame();
    void resizeWindow(const QSize &size);
    void makeWindowSmall();
    QPoint onMap(double latitude, double longitude) const;
    QPoint onMap(const MissionModel::Waypoint &waypoint) const { return onMap(waypoint.latitude, waypoint.longitude); }
    QQuickItem *missionList() const;
    QQuickItem *rowInTheList(int index) const;
    QPoint handleOf(const QQuickItem *row) const { return row->mapToScene({12, row->height() / 2}).toPoint(); }
    QQuickItem *altitudeBox() const;
    QQuickItem *defaultAltitudeBox() const;
    QPoint centerOf(const QQuickItem *item) const;
    QPoint plusOf(const QQuickItem *box) const { return centerOf(box) + QPoint(int(box->width() * 0.43), 0); }
    void type(const QString &text);
    void drag(QPoint from, QPoint by);
    void acceptDialog(QObject *dialog);
    void press(QKeySequence::StandardKey key) { QTest::keySequence(m_window, QKeySequence(key)); }
    void press(Qt::Key key, Qt::KeyboardModifiers modifiers = {}) { QTest::keyClick(m_window, key, modifiers); }

    std::unique_ptr<Language> m_language;
    std::unique_ptr<GcsCore> m_core;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QQuickWindow *m_window = nullptr;
    MapProjection *m_projection = nullptr;
    QQuickItem *m_map = nullptr;
};

static QQuickItem *findItem(const QQuickItem *parent, const std::function<bool(QQuickItem *)> &matches)
{
    const QList<QQuickItem *> children = parent->childItems();
    for (QQuickItem *child : children) {
        if (matches(child))
            return child;
        if (QQuickItem *found = findItem(child, matches))
            return found;
    }
    return nullptr;
}

static QQuickItem *findByType(const QQuickItem *parent, const char *type)
{
    return findItem(parent, [type](const QQuickItem *item) { return item->inherits(type); });
}

// What a screen reader calls the item. Without a name of its own, a button is called by its text.
static QString nameOf(QQuickItem *item)
{
    const QAccessibleInterface *accessible = QAccessible::queryAccessibleInterface(item);
    const QString name = accessible ? accessible->text(QAccessible::Name) : QString();
    return name.isEmpty() ? item->property("text").toString() : name;
}

static QQuickItem *findByName(const QQuickItem *parent, const QString &name)
{
    return findItem(parent, [&name](QQuickItem *item) { return nameOf(item) == name; });
}

// What a screen reader does with a control instead of a click. It has to find the control first.
static bool act(QQuickItem *control, const QString &action)
{
    QAccessibleInterface *accessible = control ? QAccessible::queryAccessibleInterface(control) : nullptr;
    if (!accessible || accessible->parent()->indexOfChild(accessible) < 0
        || !accessible->actionInterface()->actionNames().contains(action))
        return false;
    accessible->actionInterface()->doAction(action);
    return true;
}

// Whether all of the item can be seen. The window, or a list or panel around the item, could cut something off.
static bool isInSight(const QQuickItem *item)
{
    const QRectF place = item->mapRectToScene({0, 0, item->width(), item->height()});
    if (!QRectF(QPointF(), item->window()->size()).contains(place))
        return false;
    for (const QQuickItem *view = item->parentItem(); view; view = view->parentItem()) {
        if (view->clip() && !view->mapRectToScene({0, 0, view->width(), view->height()}).contains(place))
            return false;
    }
    return true;
}

// The waypoint that the list or the map shows as selected.
static int selectedIn(const QQuickItem *view)
{
    const QQuickItem *item = findItem(view, [](const QQuickItem *item) { return item->property("selected").toBool(); });
    return item ? item->property("index").toInt() : -1;
}

void TestUi::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QQuickStyle::setStyle(QStringLiteral("Material"));
}

void TestUi::init()
{
    cleanup();
    // An error in QML is only a warning.
    QTest::failOnWarning(QRegularExpression(QStringLiteral("\\.qml:")));

    m_language = std::make_unique<Language>(QStringList{QStringLiteral("en")});
    LinkConfig config;
    config.bindAddress = QHostAddress(QHostAddress::LocalHost);
    config.port = 0;
    m_core = std::make_unique<GcsCore>(config);
    m_engine = std::make_unique<QQmlApplicationEngine>();
    m_engine->loadFromModule("MiniGcs", "Main");
    QVERIFY(!m_engine->rootObjects().isEmpty());

    m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
    // The screen of the offscreen platform is a small one.
    m_window->showNormal();
    m_projection = m_window->findChild<MapProjection *>();
    m_map = qobject_cast<QQuickItem *>(m_projection->parent());
    m_window->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(m_window));
    resizeWindow({1480, 920});
}

void TestUi::cleanup()
{
    m_engine.reset();
    m_core.reset();
    m_language.reset();
}

QPoint TestUi::onMap(double latitude, double longitude) const
{
    return m_map->mapToScene(m_projection->toScreen(latitude, longitude)).toPoint();
}

QQuickItem *TestUi::missionList() const
{
    return findItem(m_window->contentItem(), [this](const QQuickItem *item) {
        return item->inherits("QQuickListView") && item->property("model").value<MissionModel *>() == m_core->mission();
    });
}

QQuickItem *TestUi::rowInTheList(int index) const
{
    QQuickItem *row = nullptr;
    QMetaObject::invokeMethod(missionList(), "itemAtIndex", qReturnArg(row), index);
    return row;
}

QQuickItem *TestUi::altitudeBox() const
{
    return findByType(missionList(), "QQuickSpinBox");
}

// The first box in the window while the mission is empty.
QQuickItem *TestUi::defaultAltitudeBox() const
{
    return findByType(m_window->contentItem(), "QQuickSpinBox");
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

void TestUi::type(const QString &text)
{
    press(QKeySequence::SelectAll);
    for (const QChar character : text)
        QTest::keyClick(m_window, character.toLatin1());
}

// Takes the file that is selected when the dialog appears.
void TestUi::acceptDialog(QObject *dialog)
{
    QTRY_VERIFY(dialog->property("visible").toBool());
    QMetaObject::invokeMethod(dialog, "accept");
    QTRY_VERIFY(!dialog->property("visible").toBool());
}

// Shows the start of a log of one minute.
void TestUi::openALog()
{
    QTemporaryFile log;
    QVERIFY(log.open());
    log.write(telemetrylog::kMagic, telemetrylog::kMagicSize);
    QDataStream stream(&log);
    stream.setVersion(telemetrylog::kStreamVersion);
    stream << qint64(0) << QByteArray() << qint64(60000) << QByteArray();
    log.close();
    QVERIFY(m_core->openReplay(log.fileName()));
    m_core->replay()->pause();
    m_core->replay()->seek(0);
}

// Twelve waypoints with a survey area and a fence around them.
void TestUi::drawEverything()
{
    for (int i = 0; i < 12; ++i)
        m_core->mission()->append(39.9205 + i * 0.0002, 32.8535);
    for (const QPointF &corner : {QPointF(39.9200, 32.8525), QPointF(39.9230, 32.8525), QPointF(39.9230, 32.8545)}) {
        m_core->surveyArea()->append(corner.x(), corner.y());
        m_core->geofence()->append(corner.x(), corner.y());
    }
}

void TestUi::setFlightMode(proto::FlightMode mode, bool armed)
{
    const QList<proto::Packet> packets = proto::FrameParser().feed(proto::encode(proto::Heartbeat{mode, armed}, 0));
    m_core->vehicle()->handlePacket(packets.constFirst());
}

// The layouts follow a change with the next frame.
void TestUi::waitForFrame()
{
    QSignalSpy frame(m_window, &QQuickWindow::frameSwapped);
    QVERIFY(frame.wait());
}

void TestUi::resizeWindow(const QSize &size)
{
    m_window->resize(size);
    QTRY_COMPARE(m_window->contentItem()->size().toSize(), size);
    waitForFrame();
}

void TestUi::makeWindowSmall()
{
    // What is left of 1280 x 720 without the title bar and the task bar.
    QVERIFY(m_window->minimumWidth() <= 1280 && m_window->minimumHeight() <= 640);
    resizeWindow(m_window->minimumSize());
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

void TestUi::clickOnALegAddsAWaypointThere()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9225, 32.8520);
    mission->append(39.9225, 32.8560);
    const QList<MissionModel::Waypoint> before = mission->waypoints();
    const QPoint middle = (onMap(before.first()) + onMap(before.last())) / 2;

    QTest::mouseClick(m_window, Qt::LeftButton, {}, middle);
    QCOMPARE(mission->count(), 2);

    // The route takes clicks only where no marker is on top of it.
    m_map->setProperty("tool", QStringLiteral("waypoint"));
    const auto leg = [this] { return m_map->property("routePoint").value<LegPoint>().index; };
    QTest::mouseMove(m_window, onMap(before.first()) + QPoint(15, 0));
    QTest::qWait(50);
    QCOMPARE(leg(), -1);
    QTest::mouseMove(m_window, middle);
    QTRY_COMPARE(leg(), 1);

    QTest::mouseClick(m_window, Qt::LeftButton, {}, middle + QPoint(0, 5));
    QCOMPARE(mission->count(), 3);
    QCOMPARE(onMap(mission->waypoints().at(1)), middle);
    QTest::mouseClick(m_window, Qt::LeftButton, {}, middle + QPoint(0, 60));
    QCOMPARE(mission->count(), 4);
    QCOMPARE(onMap(mission->waypoints().last()), middle + QPoint(0, 60));

    press(QKeySequence::Undo);
    press(QKeySequence::Undo);
    QVERIFY(mission->waypoints() == before);
}

void TestUi::clickOnTheMapSelectsAWaypoint()
{
    MissionModel *mission = m_core->mission();
    for (const double latitude : {39.9205, 39.9215, 39.9225})
        mission->append(latitude, 32.8535);
    const QPoint second = onMap(mission->waypoints().at(1));
    const QPoint empty = second + QPoint(100, 0);
    QCOMPARE(selectedIn(m_map), -1);

    QTest::mouseClick(m_window, Qt::LeftButton, {}, second);
    QCOMPARE(selectedIn(m_map), 1);
    mission->move(0, 2);
    QCOMPARE(selectedIn(m_map), 0);

    // A deleted waypoint takes the selection with it, another one doesn't.
    QTest::mouseClick(m_window, Qt::RightButton, {}, onMap(mission->waypoints().at(1)));
    QTRY_COMPARE(mission->count(), 2);
    QCOMPARE(selectedIn(m_map), 0);
    QTest::mouseClick(m_window, Qt::RightButton, {}, second);
    QTRY_COMPARE(mission->count(), 1);
    QCOMPARE(selectedIn(m_map), -1);

    m_map->setProperty("tool", QStringLiteral("waypoint"));
    QTest::mouseClick(m_window, Qt::LeftButton, {}, empty);
    QCOMPARE(selectedIn(m_map), 1);
    m_map->setProperty("tool", QStringLiteral("pan"));
    QTest::mouseClick(m_window, Qt::LeftButton, {}, empty + QPoint(0, 100));
    QCOMPARE(selectedIn(m_map), -1);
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

void TestUi::keysPressTheButtonsOnTheMap()
{
    const auto tool = [this] { return m_map->property("tool").toString(); };
    press(Qt::Key_W);
    QCOMPARE(tool(), QStringLiteral("waypoint"));
    press(Qt::Key_S);
    QCOMPARE(tool(), QStringLiteral("survey"));
    press(Qt::Key_G);
    QCOMPARE(tool(), QStringLiteral("fence"));
    press(Qt::Key_P);
    QCOMPARE(tool(), QStringLiteral("pan"));

    const double zoom = m_projection->zoomLevel();
    press(Qt::Key_Plus);
    QCOMPARE(m_projection->zoomLevel(), zoom + 0.5);
    press(Qt::Key_Minus);
    QCOMPARE(m_projection->zoomLevel(), zoom);
    press(Qt::Key_F);
    QVERIFY(m_map->property("followVehicle").toBool());

    // A number field keeps its keys.
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(defaultAltitudeBox()));
    press(Qt::Key_W);
    press(Qt::Key_Minus);
    QCOMPARE(tool(), QStringLiteral("pan"));
    QCOMPARE(m_projection->zoomLevel(), zoom);
}

void TestUi::arrowKeysMoveTheSelectedWaypoint()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    const MissionModel::Waypoint before = mission->waypoints().first();
    const auto position = [&] { return onMap(mission->waypoints().first()); };
    const QPoint start = position();

    // They move the map as long as nothing is selected.
    m_map->setProperty("followVehicle", true);
    press(Qt::Key_Left);
    QVERIFY(!m_map->property("followVehicle").toBool());
    press(Qt::Key_Down, Qt::ShiftModifier);
    QCOMPARE(position(), start + QPoint(50, -500));
    press(Qt::Key_Right);
    press(Qt::Key_Up, Qt::ShiftModifier);
    QCOMPARE(position(), start);
    QVERIFY(mission->waypoints().first() == before);

    QTest::mouseClick(m_window, Qt::LeftButton, {}, start);
    press(Qt::Key_Right);
    press(Qt::Key_Down);
    press(Qt::Key_Up, Qt::ShiftModifier);
    QCOMPARE(position(), start + QPoint(1, -9));
    press(QKeySequence::Undo);
    QVERIFY(mission->waypoints().first() == before);

    // The map follows when the waypoint gets to the edge.
    for (int i = 0; i < 60; ++i)
        press(Qt::Key_Up, Qt::ShiftModifier);
    QVERIFY(mission->waypoints().first().latitude > before.latitude);
    QVERIFY(m_map->contains(m_map->mapFromScene(position())));
}

void TestUi::clickOnTheMapTakesTheKeyboard()
{
    const QPoint field = centerOf(defaultAltitudeBox());
    const QPoint middle = centerOf(m_map);
    const auto *button = m_window->findChild<QQuickItem *>(QStringLiteral("undoButton"));
    QTest::mouseClick(m_window, Qt::LeftButton, {}, field);
    type(QStringLiteral("80"));
    m_map->setProperty("tool", QStringLiteral("waypoint"));
    QTest::mouseClick(m_window, Qt::LeftButton, {}, middle);
    // The number that was being typed is set before the waypoint is added.
    QCOMPARE(m_core->mission()->waypoints().first().altitude, 80.0);

    const QPoint empty = middle + QPoint(0, 100);
    const QPoint marker = middle;
    for (const QPoint place : {empty, marker, centerOf(button)}) {
        QTest::mouseClick(m_window, Qt::LeftButton, {}, field);
        QVERIFY(!m_map->hasActiveFocus());
        QTest::mouseClick(m_window, Qt::LeftButton, {}, place);
        QVERIFY(m_map->hasActiveFocus());
    }
}

void TestUi::keysSelectAndDeleteAWaypoint()
{
    MissionModel *mission = m_core->mission();
    for (const double latitude : {39.9205, 39.9215, 39.9225, 39.9235})
        mission->append(latitude, 32.8535);
    const QList<MissionModel::Waypoint> before = mission->waypoints();
    QTRY_VERIFY(rowInTheList(3));

    press(Qt::Key_PageDown);
    press(Qt::Key_PageDown);
    QCOMPARE(selectedIn(m_map), 1);
    press(Qt::Key_PageUp);
    press(Qt::Key_PageUp);
    QCOMPARE(selectedIn(m_map), 0);

    // In the list the arrow keys go from row to row, on the map they move the waypoint.
    QTest::mouseClick(m_window, Qt::LeftButton, {}, handleOf(rowInTheList(0)));
    press(Qt::Key_Down);
    QCOMPARE(selectedIn(m_map), 1);
    m_map->forceActiveFocus();
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(rowInTheList(3)));
    press(Qt::Key_Up);
    QCOMPARE(selectedIn(m_map), 2);
    QVERIFY(mission->waypoints() == before);

    press(Qt::Key_Backspace);
    QVERIFY(mission->waypoints() == QList({before.at(0), before.at(1), before.at(3)}));
    QCOMPARE(selectedIn(m_map), -1);
    press(Qt::Key_Delete);
    QCOMPARE(mission->count(), 3);

    // The keys go on with the neighbours of the deleted waypoint.
    press(Qt::Key_Down);
    QCOMPARE(selectedIn(m_map), 2);
    press(Qt::Key_Delete);
    press(Qt::Key_Up);
    QCOMPARE(selectedIn(m_map), 1);
    press(Qt::Key_Up);
    press(Qt::Key_Delete);
    press(Qt::Key_Down);
    QCOMPARE(selectedIn(m_map), 0);
    QVERIFY(mission->waypoints() == QList({before.at(1)}));

    // A number field keeps its keys.
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(altitudeBox()));
    QCOMPARE(selectedIn(m_map), 0);
    press(Qt::Key_Backspace);
    press(Qt::Key_Delete);
    QCOMPARE(mission->count(), 1);

    m_map->setProperty("tool", QStringLiteral("waypoint"));
    press(Qt::Key_Escape);
    QCOMPARE(selectedIn(m_map), -1);
    QCOMPARE(m_map->property("tool").toString(), QStringLiteral("pan"));
}

void TestUi::listOfShortcuts()
{
    const auto *list = m_window->findChild<QObject *>(QStringLiteral("shortcutList"));
    const auto *button = m_window->findChild<QQuickItem *>(QStringLiteral("shortcutsButton"));
    QVERIFY(list && button);
    press(Qt::Key_Question);
    QTRY_VERIFY(list->property("opened").toBool());
    press(Qt::Key_W);
    QCOMPARE(m_map->property("tool").toString(), QStringLiteral("pan"));
    press(Qt::Key_Escape);
    QTRY_VERIFY(!list->property("visible").toBool());
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(button));
    QTRY_VERIFY(list->property("opened").toBool());

    // Every key of a button on the map is in the list.
    QStringList keys;
    findItem(m_map, [&keys](const QQuickItem *item) {
        const QString key = item->property("key").toString();
        if (!key.isEmpty())
            keys.append(key == QLatin1Char('-') ? QStringLiteral("−") : key);
        return false;
    });
    QCOMPARE(keys.size(), 8);
    const auto *content = list->property("contentItem").value<QQuickItem *>();
    for (const QString &key : std::as_const(keys))
        QVERIFY2(findItem(content, [&key](const QQuickItem *item) { return item->property("keys").toString() == key; }),
                 qPrintable(key));
}

void TestUi::buttonsAreAboveTheMarkers()
{
    const auto *undo = m_window->findChild<QQuickItem *>(QStringLiteral("undoButton"));
    const QPointF position = m_map->mapFromItem(undo, {undo->width() / 2, undo->height() / 2});
    const GeoCoordinate underTheButton = m_projection->toCoordinate(position.x(), position.y());
    m_core->mission()->append(underTheButton.latitude, underTheButton.longitude);

    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(undo));
    QCOMPARE(m_core->mission()->count(), 0);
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

void TestUi::heldAltitudeButtonIsOneStep()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    QTRY_VERIFY(altitudeBox());
    const QQuickItem *box = altitudeBox();

    QTest::mousePress(m_window, Qt::LeftButton, {}, plusOf(box));
    QTRY_VERIFY(mission->waypoints().first().altitude >= 70);
    QTest::mouseRelease(m_window, Qt::LeftButton, {}, plusOf(box));
    QCOMPARE(m_core->history()->count(), 2);

    m_core->history()->undo();
    QCOMPARE(mission->waypoints().first().altitude, 50.0);
    QCOMPARE(box->property("value").toInt(), 50);
}

void TestUi::undoKeysInTheAltitudeField()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    QTRY_VERIFY(altitudeBox());
    const QQuickItem *box = altitudeBox();
    const auto *field = box->property("contentItem").value<QQuickItem *>();
    const auto altitude = [mission] { return mission->waypoints().first().altitude; };

    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(box));
    QTRY_VERIFY(field->hasActiveFocus());

    // While a number is being typed the keys undo the typing.
    type(QStringLiteral("12"));
    press(QKeySequence::Undo);
    QCOMPARE(mission->count(), 1);
    QVERIFY(field->property("text").toString() != QStringLiteral("12"));

    // Once it is set they undo the mission, although the field still has the focus.
    type(QStringLiteral("80"));
    QTest::keyClick(m_window, Qt::Key_Return);
    QTest::mouseClick(m_window, Qt::LeftButton, {}, plusOf(box));
    QCOMPARE(altitude(), 85.0);
    press(QKeySequence::Undo);
    QCOMPARE(altitude(), 80.0);
    press(QKeySequence::Undo);
    QCOMPARE(altitude(), 50.0);
    QCOMPARE(field->property("text").toString(), QStringLiteral("50"));
    press(QKeySequence::Redo);
    QCOMPARE(altitude(), 80.0);
}

void TestUi::saveAndOpenAFile()
{
    auto *saveDialog = m_window->findChild<QObject *>(QStringLiteral("saveDialog"));
    auto *openDialog = m_window->findChild<QObject *>(QStringLiteral("openDialog"));
    const auto *saveButton = m_window->findChild<QQuickItem *>(QStringLiteral("saveButton"));
    QVERIFY(saveDialog && openDialog && saveButton);
    QVERIFY(!saveButton->isEnabled());

    QTemporaryDir dir;
    const QUrl file = QUrl::fromLocalFile(dir.filePath(QStringLiteral("field.mission")));
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    QVERIFY(m_core->saveMission(file));

    // The dialog starts with the file that was saved last.
    mission->append(39.922, 32.854);
    QTest::mouseClick(m_window, Qt::LeftButton, {}, centerOf(saveButton));
    acceptDialog(saveDialog);

    mission->clear();
    openDialog->setProperty("selectedFile", file);
    press(QKeySequence::Open);
    acceptDialog(openDialog);
    QCOMPARE(mission->count(), 2);
}

void TestUi::openedMissionIsVisible()
{
    // Far from where the map is at the start.
    const MissionPlan plan{{{41.02, 28.96, 50}, {41.03, 28.99, 50}}, {}, {{41.01, 28.95}, {41.04, 28.95}, {41.04, 29}}};
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("istanbul.mission"));
    QVERIFY(MissionFile::save(path, plan));
    QVERIFY(m_core->openMission(QUrl::fromLocalFile(path)));

    const QRect map = m_map->mapRectToScene(m_map->boundingRect()).toRect();
    for (const MissionModel::Waypoint &waypoint : plan.waypoints)
        QVERIFY(map.contains(onMap(waypoint)));
    for (const geo::Coordinate &corner : plan.geofence)
        QVERIFY(map.contains(onMap(corner.lat, corner.lon)));
    QVERIFY(onMap(41.01, 28.95).y() - onMap(41.04, 28.95).y() > map.height() / 2);
}

void TestUi::dropAFile()
{
    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("field.mission"));
    QVERIFY(MissionFile::save(path, {{{39.9215, 32.8535, 50}}, {}, {}}));

    // On the status bar, because the whole window takes files. Older versions of Qt have no constructor for QPointF.
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
    const QPoint position(300, 10);
#else
    const QPointF position(300, 10);
#endif
    const auto drop = [this, position](const QUrl &url) {
        QMimeData data;
        data.setUrls({url});
        QDragEnterEvent enter(position, Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, {});
        QCoreApplication::sendEvent(m_window, &enter);
        if (!enter.isAccepted()) {
            QDragLeaveEvent leave;
            QCoreApplication::sendEvent(m_window, &leave);
            return false;
        }
        QDropEvent event(position, Qt::CopyAction | Qt::MoveAction, &data, Qt::LeftButton, {});
        QCoreApplication::sendEvent(m_window, &event);
        return event.isAccepted() && event.dropAction() == Qt::CopyAction;
    };

    QVERIFY(!drop(QUrl(QStringLiteral("https://example.com/field.mission"))));
    QVERIFY(drop(QUrl::fromLocalFile(path)));
    QCOMPARE(m_core->mission()->count(), 1);
}

void TestUi::clickInTheListSelectsAWaypoint()
{
    MissionModel *mission = m_core->mission();
    for (const double latitude : {39.9215, 39.9220, 39.9225, 39.9230})
        mission->append(latitude, 32.8535);
    QTRY_VERIFY(rowInTheList(3));
    const auto click = [this](int index, qreal x) {
        const QQuickItem *row = rowInTheList(index);
        QTest::mouseClick(m_window, Qt::LeftButton, {}, row->mapToScene({x, row->height() / 2}).toPoint());
    };
    const qreal handle = 12;
    const qreal coordinates = 110;
    const qreal deleteButton = rowInTheList(0)->width() - 20;
    const qreal plusButton = deleteButton - 40;
    const qreal altitude = plusButton - 40;

    click(2, coordinates);
    QCOMPARE(selectedIn(missionList()), 2);
    QCOMPARE(selectedIn(m_map), 2);
    click(3, handle);
    QCOMPARE(selectedIn(m_map), 3);
    click(1, plusButton);
    QCOMPARE(mission->waypoints().at(1).altitude, 55.0);
    QCOMPARE(selectedIn(m_map), 1);

    // A number that is still being typed is set when another field gets the focus. The click decides, not the change.
    click(2, altitude);
    QCOMPARE(selectedIn(m_map), 2);
    type(QStringLiteral("80"));
    click(1, altitude);
    QCOMPARE(mission->waypoints().at(2).altitude, 80.0);
    QCOMPARE(selectedIn(m_map), 1);

    // To delete another waypoint is not to select it.
    click(3, deleteButton);
    QCOMPARE(mission->count(), 3);
    QCOMPARE(selectedIn(m_map), 1);
}

void TestUi::pickedWaypointComesIntoSight()
{
    MissionModel *mission = m_core->mission();
    for (int i = 0; i < 40; ++i)
        mission->append(39.919 + i % 10 * 0.0004, 32.852 + i / 10 * 0.001);
    mission->setPosition(3, 41.02, 28.96);
    const auto click = [this](QPoint position) { QTest::mouseClick(m_window, Qt::LeftButton, {}, position); };
    const auto place = [](const QQuickItem *item) { return item->mapRectToScene(item->boundingRect()); };
    const auto inTheList = [&](int index) {
        const QQuickItem *row = rowInTheList(index);
        return row && place(missionList()).contains(place(row));
    };

    click(onMap(mission->waypoints().last()));
    QTRY_VERIFY(inTheList(39));
    click(onMap(mission->waypoints().at(1)));
    QTRY_VERIFY(inTheList(1));

    // The map stays where it is while the waypoint is on it, or while it follows the vehicle.
    const auto position = [&](int index) { return onMap(mission->waypoints().at(index)); };
    const QPoint before = position(1);
    click(centerOf(rowInTheList(1)));
    QCOMPARE(position(1), before);
    m_map->setProperty("followVehicle", true);
    click(handleOf(rowInTheList(3)));
    QCOMPARE(position(1), before);
    m_map->setProperty("followVehicle", false);
    click(handleOf(rowInTheList(3)));
    QCOMPARE(position(3), place(m_map).center().toPoint());

    // A marker at the edge must not run away from the mouse.
    const QPoint edge = place(m_map).topLeft().toPoint() + QPoint(20, 300);
    m_projection->panBy(edge.x() - position(3).x(), edge.y() - position(3).y());
    click(edge);
    QCOMPARE(selectedIn(m_map), 3);
    QCOMPARE(position(3), edge);
}

void TestUi::dragARowInTheList()
{
    MissionModel *mission = m_core->mission();
    for (const double latitude : {39.9215, 39.9220, 39.9225, 39.9230})
        mission->append(latitude, 32.8535);
    const QList<MissionModel::Waypoint> before = mission->waypoints();
    QTRY_VERIFY(rowInTheList(3));
    const QPoint first = handleOf(rowInTheList(0));
    const QPoint third = handleOf(rowInTheList(2));
    const QQuickItem *card = rowInTheList(2)->childItems().constFirst();

    // The other rows make room, but the mission stays as it is until the row is dropped.
    QTest::mousePress(m_window, Qt::LeftButton, {}, first);
    QTest::mouseMove(m_window, third);
    QTRY_COMPARE(handleOf(card), handleOf(rowInTheList(1)));
    QVERIFY(mission->waypoints() == before);
    QTest::mouseRelease(m_window, Qt::LeftButton, {}, third);
    QVERIFY(mission->waypoints() == QList({before.at(1), before.at(2), before.at(0), before.at(3)}));
    QTRY_COMPARE(handleOf(card), handleOf(rowInTheList(1)));

    press(QKeySequence::Undo);
    QVERIFY(mission->waypoints() == before);
    QTRY_COMPARE(handleOf(card), third);
    QTest::mouseClick(m_window, Qt::LeftButton, {}, third);
    QVERIFY(mission->waypoints() == before);
}

void TestUi::listScrollsUnderTheHeldRow()
{
    MissionModel *mission = m_core->mission();
    for (int i = 0; i < 40; ++i)
        mission->append(39.92 + i * 0.0001, 32.8535);
    const QList<MissionModel::Waypoint> before = mission->waypoints();
    QQuickItem *list = missionList();
    list->setProperty("contentY", 48);
    QTRY_VERIFY(rowInTheList(1));

    const QPoint start = handleOf(rowInTheList(1));
    const QPoint below = start + QPoint(0, int(list->height()) + 200);
    QTest::mousePress(m_window, Qt::LeftButton, {}, start);
    QTest::mouseMove(m_window, below);
    QTRY_VERIFY(list->property("atYEnd").toBool());

    // The rows that can be seen stay where they are when the row is dropped.
    const QQuickItem *card = rowInTheList(39)->childItems().constFirst();
    QTRY_COMPARE(handleOf(card), handleOf(rowInTheList(38)));
    const QPoint place = handleOf(card);
    QTest::mouseRelease(m_window, Qt::LeftButton, {}, below);
    QCOMPARE(mission->waypoints().last(), before.at(1));
    QTest::qWait(50);
    QCOMPARE(handleOf(card), place);
}

void TestUi::tabWalksOverTheMap()
{
    const auto focused = [this] { return m_window->activeFocusItem()->property("text").toString(); };
    QStringList reached;
    do {
        press(Qt::Key_Tab);
        reached.append(focused());
    } while (focused() != QStringLiteral("Follow") && reached.size() < 30);
    const QString order = reached.join(QLatin1Char(' '));
    QVERIFY2(order.endsWith(QStringLiteral("Pan Waypoint Survey area Geofence + − Center Follow")), qPrintable(order));

    // The button keeps the keyboard, so that Space can be pressed again.
    for (const bool follow : {true, false}) {
        press(Qt::Key_Space);
        QCOMPARE(m_map->property("followVehicle").toBool(), follow);
        QCOMPARE(focused(), QStringLiteral("Follow"));
    }

    for (int i = 0; i < 8; ++i)
        press(Qt::Key_Backtab, Qt::ShiftModifier);
    QVERIFY(m_map->hasActiveFocus());
}

void TestUi::screenReaderPressesTheButtonsOnTheMap()
{
    const double zoom = m_projection->zoomLevel();
    QVERIFY(act(findByName(m_map, QStringLiteral("Zoom in")), QAccessibleActionInterface::pressAction()));
    QCOMPARE(m_projection->zoomLevel(), zoom + 0.5);

    for (const QString &action :
         {QAccessibleActionInterface::pressAction(), QAccessibleActionInterface::toggleAction()}) {
        QVERIFY(act(findByName(m_map, QStringLiteral("Waypoint")), action));
        QCOMPARE(m_map->property("tool").toString(), QStringLiteral("waypoint"));
        QVERIFY(act(findByName(m_map, QStringLiteral("Pan")), action));
        QCOMPARE(m_map->property("tool").toString(), QStringLiteral("pan"));
        for (const bool follow : {true, false}) {
            QVERIFY(act(findByName(m_map, QStringLiteral("Follow the vehicle")), action));
            QCOMPARE(m_map->property("followVehicle").toBool(), follow);
        }
    }
}

void TestUi::screenReaderChangesAnAltitude()
{
    MissionModel *mission = m_core->mission();
    mission->append(39.9215, 32.8535);
    QTRY_VERIFY(altitudeBox());

    QVERIFY(act(altitudeBox(), QAccessibleActionInterface::increaseAction()));
    QCOMPARE(mission->waypoints().first().altitude, 55.0);
    QVERIFY(act(altitudeBox(), QAccessibleActionInterface::decreaseAction()));
    QCOMPARE(mission->waypoints().first().altitude, 50.0);
    press(QKeySequence::Undo);
    QCOMPARE(mission->waypoints().first().altitude, 55.0);

    // The keyboard goes to the field in the box.
    QCOMPARE(nameOf(altitudeBox()), QStringLiteral("Altitude of waypoint 1 (m)"));
    QCOMPARE(nameOf(altitudeBox()->property("contentItem").value<QQuickItem *>()), nameOf(altitudeBox()));
}

void TestUi::screenReaderOpensATab()
{
    const QQuickItem *bar = findByType(m_window->contentItem(), "QQuickTabBar");
    QVERIFY(bar);
    int index = 0;
    for (const char *name : {"Mission", "Replay", "Events"}) {
        QVERIFY2(act(findByName(bar, QLatin1String(name)), QAccessibleActionInterface::pressAction()), name);
        QCOMPARE(bar->property("currentIndex").toInt(), index++);
    }
}

void TestUi::everyControlHasANameOfItsOwn()
{
    // A waypoint and a log, so that their rows are there too.
    m_core->mission()->append(39.9215, 32.8535);
    QTRY_VERIFY(altitudeBox());
    QTemporaryFile log(m_core->logDirectory() + QStringLiteral("/XXXXXX.mgl"));
    QVERIFY(log.open());
    // On Linux the file is not in the folder before somebody asks for its name.
    const QString logName = QFileInfo(log).fileName();
    m_core->refreshRecordings();

    QStringList names;
    findItem(m_window->contentItem(), [&names](QQuickItem *item) {
        for (const char *type : {"QQuickAbstractButton", "QQuickSpinBox", "QQuickComboBox", "QQuickSlider",
                                 "QQuickProgressBar"}) {
            if (item->inherits(type))
                names.append(nameOf(item));
        }
        return false;
    });
    QVERIFY(names.contains(QStringLiteral("Delete waypoint 1")));
    QVERIFY(names.contains(QStringLiteral("Undo: add waypoint 1")));
    QVERIFY(names.contains(logName));
    const QRegularExpression word(QStringLiteral("[a-zA-Z]{2}"));
    for (const QString &name : std::as_const(names))
        QVERIFY2(name.contains(word) && names.count(name) == 1, qPrintable(name));
}

void TestUi::keysAndScreenReaderMoveTheReplay()
{
    openALog();
    QQuickItem *slider = findByType(m_window->contentItem(), "QQuickSlider");
    QVERIFY(slider);
    slider->forceActiveFocus();
    press(Qt::Key_Right);
    press(Qt::Key_Right);
    QCOMPARE(m_core->replay()->position(), 10000.0);
    QVERIFY(act(slider, QAccessibleActionInterface::increaseAction()));
    QCOMPARE(m_core->replay()->position(), 15000.0);
    QVERIFY(act(slider, QAccessibleActionInterface::decreaseAction()));
    QCOMPARE(m_core->replay()->position(), 10000.0);
}

void TestUi::screenReaderReadsTheTelemetry()
{
    for (const char *value :
         {"Loss 0.0 %", "Link lost", "Battery - 0.0V  0A", "Link - LQ 100 %", "Alt 0.0 m", "Home -"})
        QVERIFY2(findByName(m_window->contentItem(), QLatin1String(value)), value);
}

void TestUi::screenReaderSaysNewMessages()
{
#if QT_VERSION < QT_VERSION_CHECK(6, 8, 0)
    QSKIP("Qt can say a message aloud since 6.8.");
#else
    static QStringList said;
    const auto previous = QAccessible::installUpdateHandler([](QAccessibleEvent *event) {
        if (event->type() == QAccessible::Announcement)
            said.append(static_cast<QAccessibleAnnouncementEvent *>(event)->message());
    });
    QVERIFY(!m_core->openMission(QUrl::fromLocalFile(QStringLiteral("/missing.mission"))));
    QAccessible::installUpdateHandler(previous);
    QCOMPARE(said.size(), 1);
    QVERIFY(said.first().contains(QStringLiteral("missing.mission")));
#endif
}

void TestUi::commandsFollowTheFlightMode()
{
    const QQuickItem *mission = findByName(m_window->contentItem(), QStringLiteral("Start mission"));
    const QQuickItem *back = findByName(m_window->contentItem(), QStringLiteral("Return to launch"));
    QVERIFY(mission && back);
    m_core->mission()->append(39.9215, 32.8535);
    m_core->mission()->setOnVehicle(m_core->mission()->waypoints());

    const auto isHighlighted = [](const QQuickItem *button) { return button->property("highlighted").toBool(); };
    setFlightMode(proto::FlightMode::Hold, true);
    QVERIFY(isHighlighted(mission) && !isHighlighted(back));
    setFlightMode(proto::FlightMode::Mission, true);
    QVERIFY(!isHighlighted(mission) && !isHighlighted(back));
    setFlightMode(proto::FlightMode::ReturnToLaunch, true);
    QVERIFY(isHighlighted(mission) && isHighlighted(back));
}

void TestUi::smallScreenOpensAMaximizedWindow()
{
    m_engine->loadFromModule("MiniGcs", "Main");
    const auto *window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constLast());
    QVERIFY(window != m_window);
    const QSize screen = window->screen()->size();
    QCOMPARE(window->visibility(), screen.height() < 1000 ? QWindow::Maximized : QWindow::Windowed);
}

void TestUi::commandsFitIntoASmallWindow()
{
    makeWindowSmall();
    for (const char *name : {"ARM", "TAKEOFF", "Return to launch", "LAND", "Takeoff altitude (m)"}) {
        const QQuickItem *control = findByName(m_window->contentItem(), QLatin1String(name));
        QVERIFY2(control && isInSight(control), name);
        QVERIFY2(control->width() >= control->implicitWidth(), name);
    }
}

void TestUi::tabReachesEverythingInASmallWindow()
{
    drawEverything();
    makeWindowSmall();

    QStringList reached;
    for (const Qt::Key key : {Qt::Key_Tab, Qt::Key_Backtab}) {
        do {
            press(key);
            QQuickItem *control = m_window->activeFocusItem();
            reached.append(nameOf(control));
            QVERIFY2(isInSight(control), qPrintable(reached.last()));
        } while (!m_map->hasActiveFocus() && reached.size() < 200);
    }
    for (const char *name : {"Open…", "Delete waypoint 1", "Delete waypoint 12", "Line angle (°)", "Generate",
                             "Clear geofence", "Takeoff altitude (m)"})
        QVERIFY2(reached.contains(QString::fromUtf8(name)), name);
}

void TestUi::wheelScrollsALowPanel()
{
    drawEverything();
    makeWindowSmall();
    const QQuickItem *button = findByName(m_window->contentItem(), QStringLiteral("Clear geofence"));
    QVERIFY(button && !isInSight(button));

    const QPoint besideTheList = centerOf(findByName(m_window->contentItem(), QStringLiteral("Generate")));
    for (int i = 0; i < 10; ++i)
        QTest::wheelEvent(m_window, besideTheList, {0, -120});
    QTRY_VERIFY(isInSight(button));

    // With more room there is nothing to scroll.
    resizeWindow({1480, 920});
    QVERIFY(isInSight(button));
    QVERIFY(isInSight(findByName(m_window->contentItem(), QStringLiteral("Open…"))));
}

void TestUi::replayFitsIntoASmallWindow()
{
    openALog();
    resizeWindow({1280, 640});
    for (const char *name : {"Record", "Close the log", "Position", "Duration 1:00", "Packets 0"}) {
        const QQuickItem *item = findByName(m_window->contentItem(), QLatin1String(name));
        QVERIFY2(item && isInSight(item), name);
    }
}

void TestUi::surveySettingsComeWithTheArea()
{
    const QQuickItem *spacing = findByName(m_window->contentItem(), QStringLiteral("Line spacing (m)"));
    const QQuickItem *button = findByName(m_window->contentItem(), QStringLiteral("Generate"));
    QVERIFY(spacing && !spacing->isVisible());
    QVERIFY(button && !button->isVisible());
    m_core->surveyArea()->append(39.9215, 32.8535);
    QVERIFY(spacing->isVisible() && button->isVisible());
    QVERIFY(!button->isEnabled());
    m_core->surveyArea()->append(39.9225, 32.8535);
    m_core->surveyArea()->append(39.9225, 32.8545);
    QVERIFY(button->isEnabled());
    press(QKeySequence::Undo);
    QVERIFY(!button->isEnabled());
}

void TestUi::hintsDoNotCoverTheCoordinates()
{
    makeWindowSmall();
    // The longest hint, and the coordinates of the cursor.
    press(Qt::Key_G);
    QTest::mouseMove(m_window, centerOf(m_map));

    const auto placeOf = [this](const QString &text) {
        const QQuickItem *item = findItem(m_map, [&text](const QQuickItem *item) {
            return item->property("text").toString().contains(text);
        });
        while (item && item->parentItem() != m_map)
            item = item->parentItem();
        return item ? item->mapRectToItem(m_map, {0, 0, item->width(), item->height()}) : QRectF();
    };
    QTRY_VERIFY(!placeOf(QStringLiteral(", 32.8")).isEmpty());
    waitForFrame();
    const QRectF hint = placeOf(QStringLiteral("Click: add fence corner"));
    QVERIFY(QRectF(0, 0, m_map->width(), m_map->height()).contains(hint));
    QVERIFY(!hint.intersects(placeOf(QStringLiteral(", 32.8"))));
}

QTEST_MAIN(TestUi)
#include "tst_ui.moc"
