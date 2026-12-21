#pragma once

#include <QObject>

class AppSettings : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool darkMode
               READ darkMode
               WRITE setDarkMode
               NOTIFY darkModeChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool darkMode() const;
    void setDarkMode(bool enabled);

signals:
    void darkModeChanged();

private:
    bool m_darkMode = true;
};
