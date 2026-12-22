#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QTranslator>

class TranslationManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QVariantList availableLanguages
               READ availableLanguages
               NOTIFY availableLanguagesChanged)

    Q_PROPERTY(QString currentLanguage
               READ currentLanguage
               NOTIFY currentLanguageChanged)
    Q_PROPERTY(QString selectedLanguage
               READ selectedLanguage
               NOTIFY selectedLanguageChanged)
public:
    explicit TranslationManager(
        const QString &translationsPath = QStringLiteral(":/i18n"),
        QObject *parent = nullptr
        );

    QVariantList availableLanguages() const;
    QString currentLanguage() const;
    QString selectedLanguage() const;

    Q_INVOKABLE void setLanguage(const QString &language);

signals:
    void currentLanguageChanged();
    void selectedLanguageChanged();
    void availableLanguagesChanged();

private:
    QString m_translationsPath;
    QTranslator m_translator;
    QString m_currentLanguage = QStringLiteral("en");
    QString m_selectedLanguage = QStringLiteral("system");
    QVariantList m_availableLanguages;
};
