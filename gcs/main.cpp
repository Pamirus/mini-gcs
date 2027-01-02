#include "GcsCore.h"
#include "Language.h"

#include <QCommandLineParser>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(MiniGcsPlugin)

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("mini-gcs"));
    QGuiApplication::setOrganizationName(QStringLiteral("mini-gcs"));
    QGuiApplication::setApplicationVersion(QStringLiteral(MINIGCS_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Minimal Qt/QML ground control station."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption portOption(QStringLiteral("port"), QStringLiteral("UDP port to listen on."),
                                        QStringLiteral("port"), QStringLiteral("14550"));
    const QCommandLineOption bindOption(QStringLiteral("bind"), QStringLiteral("Address to bind."),
                                        QStringLiteral("address"), QStringLiteral("0.0.0.0"));
    const QCommandLineOption recordOption(QStringLiteral("record"),
                                          QStringLiteral("Start recording telemetry once the link is up."));
    const QCommandLineOption replayOption(QStringLiteral("replay"),
                                          QStringLiteral("Open a flight log (.mgl) for replay."),
                                          QStringLiteral("file"));
    const QCommandLineOption screenshotOption(QStringLiteral("screenshot"),
                                              QStringLiteral("Save a screenshot after --screenshot-delay and quit."),
                                              QStringLiteral("file"));
    const QCommandLineOption delayOption(QStringLiteral("screenshot-delay"),
                                         QStringLiteral("Delay before the screenshot, ms."), QStringLiteral("ms"),
                                         QStringLiteral("5000"));
    parser.addOptions({portOption, bindOption, recordOption, replayOption, screenshotOption, delayOption});
    parser.process(app);

    LinkConfig config;
    config.bindAddress = QHostAddress(parser.value(bindOption));
    config.port = quint16(parser.value(portOption).toUInt());

    QQuickStyle::setStyle(QStringLiteral("Material"));

    Language language(QLocale::system().uiLanguages());
    GcsCore core(config);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);
    engine.loadFromModule("MiniGcs", "Main");

    if (parser.isSet(recordOption)) {
        QObject::connect(
            core.link(), &LinkManager::connectedChanged, &core, [&core] { core.toggleRecording(); },
            Qt::SingleShotConnection);
    }
    if (parser.isSet(replayOption))
        core.openReplay(QFileInfo(parser.value(replayOption)).absoluteFilePath());

    if (parser.isSet(screenshotOption)) {
        const QString file = parser.value(screenshotOption);
        QTimer::singleShot(parser.value(delayOption).toInt(), &app, [&engine, file] {
            auto *window = engine.rootObjects().isEmpty()
                               ? nullptr
                               : qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
            if (!window || !window->grabWindow().save(file))
                qWarning("Could not save screenshot to %s", qPrintable(file));
            QCoreApplication::quit();
        });
    }

    return app.exec();
}
