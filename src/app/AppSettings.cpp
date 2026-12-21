#include "AppSettings.h"

#include <QSettings>

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    QSettings settings;

    m_darkMode = settings.value("theme/darkMode", true).toBool();
    m_language = settings.value("general/language", "system").toString();
}

bool AppSettings::darkMode() const
{
    return m_darkMode;
}

void AppSettings::setDarkMode(bool enabled)
{
    if (m_darkMode == enabled)
        return;

    m_darkMode = enabled;

    QSettings settings;
    settings.setValue("theme/darkMode", m_darkMode);

    emit darkModeChanged();
}

QString AppSettings::language() const
{
    return m_language;
}

void AppSettings::setLanguage(const QString &language)
{
    if (m_language == language || language.isEmpty())
        return;

    m_language = language;

    QSettings settings;
    settings.setValue("general/language", m_language);

    emit languageChanged();
}