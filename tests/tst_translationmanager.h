#pragma once

#include <QObject>
#include <QString>
#include <QTemporaryDir>

class TranslationManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();

    void detectsAvailableLanguages();
    void ignoresInvalidLanguageFiles();
    void alwaysProvidesSystemAndEnglish();
    void fallsBackToEnglishWhenTranslationCannotBeLoaded();
    void selectsEnglish();
    void resolvesSystemLanguage();
    void emitsSignalOnlyWhenChanged();

private:
    QTemporaryDir m_temporaryDirectory;
    QString m_translationsPath;
};
