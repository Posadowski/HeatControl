
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QCoreApplication>
#include <QQmlContext>
#include <QObject>
#include <QQuickStyle>
#include <cstdlib>

#include "src/app/AppController.h"
#include "src/app/AppSettings.h"
#include "src/app/TranslationManager.h"
#include "src/network/Esp32Client.h"

int main(int argc, char *argv[])
{
    QQuickStyle::setStyle("Basic");
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName("HeatControl");
    QCoreApplication::setApplicationName("HeatControl");
    AppSettings appSettings;
    TranslationManager translationManager;
    translationManager.setLanguage(appSettings.language());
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
    engine.rootContext()->setContextProperty(
        "translationManager",
        &translationManager
        );
    QObject::connect(
        &translationManager,
        &TranslationManager::currentLanguageChanged,
        &engine,
        &QQmlApplicationEngine::retranslate
        );
    engine.loadFromModule("HeatControl", "Main");
    appController.startMonitoring();
    return app.exec();
}
