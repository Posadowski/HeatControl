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
    void alwaysProvidesEnglish();
    void fallsBackToEnglishWhenTranslationCannotBeLoaded();
    void selectsEnglish();
    void resolvesSystemLanguage();
    void emitsSignalOnlyWhenChanged();
    void preservesAutomaticSelection();

private:
    QTemporaryDir m_temporaryDirectory;
    QString m_translationsPath;
};
