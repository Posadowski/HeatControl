#include "TranslationManager.h"

#include <utility>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QVariantMap>

TranslationManager::TranslationManager(
    const QString &translationsPath,
    QObject *parent
    )
    : QObject(parent)
    , m_translationsPath(translationsPath)
{
    // Add built-in language options.
    m_availableLanguages.append(QVariantMap{
        {"code", "system"},
        {"name", tr("System default")}
    });

    m_availableLanguages.append(QVariantMap{
        {"code", "en"},
        {"name", "English"}
    });

    // Discover compiled translation files.
    QDir translationsDirectory(m_translationsPath);

    const QFileInfoList translationFiles =
        translationsDirectory.entryInfoList(
            {"HeatControl_*.qm"},
            QDir::Files,
            QDir::Name
            );

    for (const QFileInfo &file : translationFiles) {
        QString languageCode = file.completeBaseName();
        languageCode.remove("HeatControl_");

        if (languageCode == "en")
            continue;

        const QLocale locale(languageCode);

        if (locale.language() == QLocale::C)
            continue;

        m_availableLanguages.append(QVariantMap{
            {"code", languageCode},
            {"name", locale.nativeLanguageName()}
        });
    }
}

QVariantList TranslationManager::availableLanguages() const
{
    return m_availableLanguages;
}

QString TranslationManager::currentLanguage() const
{
    return m_currentLanguage;
}

void TranslationManager::setLanguage(const QString &language)
{
    QString targetLanguage = language;

    // Resolve the system language.
    if (targetLanguage == "system") {
        const QLocale systemLocale = QLocale::system();
        targetLanguage = "en";

        for (const QVariant &entry : std::as_const(m_availableLanguages)) {
            const QVariantMap languageInfo = entry.toMap();
            const QString code = languageInfo.value("code").toString();

            if (code == "system" || code == "en")
                continue;

            if (QLocale(code).language() == systemLocale.language()) {
                targetLanguage = code;
                break;
            }
        }
    }

    // Fall back to English if the requested language is unavailable.
    bool languageAvailable = (targetLanguage == "en");

    for (const QVariant &entry : std::as_const(m_availableLanguages)) {
        if (entry.toMap().value("code").toString() == targetLanguage) {
            languageAvailable = true;
            break;
        }
    }

    if (!languageAvailable)
        targetLanguage = "en";

    if (targetLanguage == m_currentLanguage)
        return;

    QCoreApplication::removeTranslator(&m_translator);

    // Load the selected translation.
    if (targetLanguage != "en") {
        const QString translationFile =
            QDir(m_translationsPath).filePath(
                QString("HeatControl_%1.qm").arg(targetLanguage)
                );

        if (!m_translator.load(translationFile)) {
            targetLanguage = "en";
        } else {
            QCoreApplication::installTranslator(&m_translator);
        }
    }

    // Do not emit the signal if the effective language did not change.
    if (targetLanguage == m_currentLanguage)
        return;

    m_currentLanguage = targetLanguage;
    emit currentLanguageChanged();
}