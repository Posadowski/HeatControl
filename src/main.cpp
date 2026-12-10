
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QObject>
#include <cstdlib>

#include "src/app/AppController.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    AppController appController;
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
    appController.startMonitoring();
    engine.loadFromModule("HeatControl", "Main");

    return app.exec();
}
