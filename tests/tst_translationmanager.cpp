#include "tst_translationmanager.h"

#include "src/app/TranslationManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QVariantMap>

void TranslationManagerTest::initTestCase()
{
    QCoreApplication::setOrganizationName("HeatControlTests");
    QCoreApplication::setApplicationName("TranslationManagerTests");
}

void TranslationManagerTest::init()
{
    QVERIFY(m_temporaryDirectory.isValid());

    m_translationsPath = m_temporaryDirectory.path();

    // Create test translation files.
    const QStringList languageFiles = {
        "HeatControl_pl.qm",
        "HeatControl_de.qm",
        "HeatControl_invalid.qm"
    };

    for (const QString &fileName : languageFiles) {
        QFile file(QDir(m_translationsPath).filePath(fileName));
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("invalid translation data");
        file.close();
    }
}

void TranslationManagerTest::cleanup()
{
}

void TranslationManagerTest::detectsAvailableLanguages()
{
    TranslationManager manager(m_translationsPath);

    QStringList detectedLanguages;

    for (const QVariant &entry : manager.availableLanguages()) {
        detectedLanguages.append(
            entry.toMap().value("code").toString()
            );
    }

    QVERIFY(detectedLanguages.contains("pl"));
    QVERIFY(detectedLanguages.contains("de"));
    QVERIFY(!detectedLanguages.contains("invalid"));
}

void TranslationManagerTest::ignoresInvalidLanguageFiles()
{
    TranslationManager manager(m_translationsPath);

    QStringList detectedLanguages;

    for (const QVariant &entry : manager.availableLanguages()) {
        detectedLanguages.append(
            entry.toMap().value("code").toString()
            );
    }

    QVERIFY(!detectedLanguages.contains("invalid"));
}

void TranslationManagerTest::alwaysProvidesEnglish()
{
    TranslationManager manager(m_translationsPath);

    QStringList detectedLanguages;

    for (const QVariant &entry : manager.availableLanguages()) {
        detectedLanguages.append(
            entry.toMap().value("code").toString()
            );
    }

    QVERIFY(detectedLanguages.contains("en"));    
}

void TranslationManagerTest::fallsBackToEnglishWhenTranslationCannotBeLoaded()
{
    TranslationManager manager(m_translationsPath);

    manager.setLanguage("pl");

    QCOMPARE(manager.currentLanguage(), QString("en"));
}

void TranslationManagerTest::selectsEnglish()
{
    TranslationManager manager(m_translationsPath);

    manager.setLanguage("en");

    QCOMPARE(manager.currentLanguage(), QString("en"));
}

void TranslationManagerTest::resolvesSystemLanguage()
{
    TranslationManager manager(m_translationsPath);

    manager.setLanguage("system");

    const QString systemLanguage =
        QLocale::system().language() == QLocale::Polish
            ? QString("pl")
            : QString("en");

    // Invalid translation files must fall back to English.
    QCOMPARE(manager.currentLanguage(), systemLanguage == "pl"
                                            ? QString("en")
                                            : systemLanguage);
}

void TranslationManagerTest::emitsSignalOnlyWhenChanged()
{
    TranslationManager manager(m_translationsPath);

    QSignalSpy spy(
        &manager,
        &TranslationManager::currentLanguageChanged
        );

    QVERIFY(spy.isValid());

    manager.setLanguage("en");
    QCOMPARE(spy.count(), 0);

    manager.setLanguage("pl");
    QCOMPARE(spy.count(), 0);

    manager.setLanguage("unknown");
    QCOMPARE(spy.count(), 0);
}

void TranslationManagerTest::preservesAutomaticSelection()
{
    TranslationManager manager(m_translationsPath);

    manager.setLanguage("system");

    QCOMPARE(manager.selectedLanguage(), QString("system"));
    QCOMPARE(manager.currentLanguage(), QString("en"));
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    TranslationManagerTest test;
    return QTest::qExec(&test, argc, argv);
}
