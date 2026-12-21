#include "tst_appsettings.h"

#include "src/app/AppSettings.h"

#include <QCoreApplication>
#include <QSettings>
#include <QSignalSpy>

void AppSettingsTest::initTestCase()
{
    QCoreApplication::setOrganizationName("HeatControlTests");
    QCoreApplication::setApplicationName("AppSettingsTests");

    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(
        QSettings::IniFormat,
        QSettings::UserScope,
        QCoreApplication::applicationDirPath() + "/test-settings"
        );

    QSettings settings;
    settings.clear();
    settings.sync();
}

void AppSettingsTest::cleanup()
{
    QSettings settings;
    settings.clear();
    settings.sync();
}

void AppSettingsTest::defaultDarkMode()
{
    AppSettings settings;

    QVERIFY(settings.darkMode());
}

void AppSettingsTest::restoresSavedDarkMode()
{
    QSettings storedSettings;
    storedSettings.setValue("theme/darkMode", false);
    storedSettings.sync();

    AppSettings settings;

    QVERIFY(!settings.darkMode());
}

void AppSettingsTest::savesDarkMode()
{
    AppSettings appSettings;

    appSettings.setDarkMode(false);

    QSettings storedSettings;
    storedSettings.sync();

    QVERIFY(!storedSettings.value("theme/darkMode", true).toBool());
}

void AppSettingsTest::emitsSignalOnlyWhenChanged()
{
    AppSettings settings;
    QSignalSpy spy(&settings, &AppSettings::darkModeChanged);

    QVERIFY(spy.isValid());

    settings.setDarkMode(false);
    QCOMPARE(spy.count(), 1);

    settings.setDarkMode(false);
    QCOMPARE(spy.count(), 1);
}

void AppSettingsTest::defaultLanguage()
{
    AppSettings settings;

    QCOMPARE(settings.language(), QString("system"));
}

void AppSettingsTest::restoresSavedLanguage()
{
    QSettings storedSettings;
    storedSettings.setValue("general/language", "pl");
    storedSettings.sync();

    AppSettings settings;

    QCOMPARE(settings.language(), QString("pl"));
}

void AppSettingsTest::savesLanguage()
{
    AppSettings appSettings;

    appSettings.setLanguage("pl");

    QSettings storedSettings;
    storedSettings.sync();

    QCOMPARE(
        storedSettings.value("general/language").toString(),
        QString("pl")
        );
}

void AppSettingsTest::ignoresEmptyLanguage()
{
    AppSettings settings;

    settings.setLanguage("");

    QCOMPARE(settings.language(), QString("system"));

    QSettings storedSettings;

    QCOMPARE(
        storedSettings.value("general/language", "system").toString(),
        QString("system")
        );
}

void AppSettingsTest::emitsLanguageSignalOnlyWhenChanged()
{
    AppSettings settings;
    QSignalSpy spy(&settings, &AppSettings::languageChanged);

    QVERIFY(spy.isValid());

    settings.setLanguage("pl");
    QCOMPARE(spy.count(), 1);

    settings.setLanguage("pl");
    QCOMPARE(spy.count(), 1);

    settings.setLanguage("en");
    QCOMPARE(spy.count(), 2);
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    AppSettingsTest test;
    return QTest::qExec(&test, argc, argv);
}