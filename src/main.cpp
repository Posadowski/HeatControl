
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QObject>
#include <QQuickStyle>
#include <cstdlib>

#include "src/app/AppController.h"
#include "src/network/Esp32Client.h"
int main(int argc, char *argv[])
{
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    Esp32Client esp32Client;
    AppController appController(&esp32Client);
    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() {
            QCoreApplication::exit(EXIT_FAILURE);
        },
        Qt::QueuedConnection
    );
    engine.rootContext()->setContextProperty("appController", &appController);
    engine.loadFromModule("HeatControl", "Main");
    appController.startMonitoring();
    return app.exec();
}
