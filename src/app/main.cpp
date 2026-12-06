#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <QUrl>

#include "app/controller.h"
#include "core/version.h"
#include "core/ytdlp_extractor.h"
#include "platform/api/platform.h"

int main(int argc, char* argv[]) {
    QSurfaceFormat fmt;
    fmt.setSamples(4);  // smooth vector icons and rounded shapes
    QSurfaceFormat::setDefaultFormat(fmt);

    QGuiApplication app(argc, argv);
    app.setOrganizationName("NevaraTube");
    app.setApplicationName("NevaraTube");
    app.setApplicationVersion(QString::fromLatin1(nt::kVersion));
    app.setWindowIcon(QIcon(QStringLiteral(":/icons/nevatube-256.png")));
    QQuickStyle::setStyle("Basic");  // our own design system draws everything

    auto process = nt::platform::createProcess();
    auto paths = nt::platform::createPaths();
    auto services = nt::platform::createServices();
    nt::YtDlpExtractor extractor(*process);

    AppController controller(extractor, *process, *paths, *services);
    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &controller,
                     [&controller](Qt::ApplicationState s) {
                         if (s == Qt::ApplicationActive) controller.refreshStorage();
                     });

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.load(QUrl(QStringLiteral("qrc:/Nevara/Main.qml")));
    if (engine.rootObjects().isEmpty()) return -1;
    return app.exec();
}
