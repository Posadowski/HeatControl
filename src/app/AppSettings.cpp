#include "AppSettings.h"

#include <QSettings>

AppSettings::AppSettings(QObject *parent)
    : QObject(parent)
{
    QSettings settings;

    m_darkMode = settings.value("theme/darkMode", true).toBool();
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
