
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QObject>
#include <QQuickStyle>
#include <QLocale>
#include <QTranslator>
#include <cstdlib>

#include "src/app/AppController.h"
#include "src/app/AppSettings.h"
#include "src/network/Esp32Client.h"
int main(int argc, char *argv[])
{
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("HeatControl");
    QCoreApplication::setApplicationName("HeatControl");
    QTranslator translator;

    if (QLocale::system().language() == QLocale::Polish) {
        if (translator.load(":/i18n/HeatControl_pl.qm")) {
            app.installTranslator(&translator);
        }
    }
    AppSettings appSettings;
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
    engine.rootContext()->setContextProperty("appSettings", &appSettings);
    engine.loadFromModule("HeatControl", "Main");
    appController.startMonitoring();
    return app.exec();
}
