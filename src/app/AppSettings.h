#pragma once

#include <QObject>
#include <QString>

class AppSettings : public QObject
{
    Q_OBJECT

    Q_PROPERTY(bool darkMode
               READ darkMode
               WRITE setDarkMode
               NOTIFY darkModeChanged)
    Q_PROPERTY(QString language
               READ language
               WRITE setLanguage
               NOTIFY languageChanged)

public:
    explicit AppSettings(QObject *parent = nullptr);

    bool darkMode() const;
    void setDarkMode(bool enabled);

    QString language() const;
    void setLanguage(const QString &language);

signals:
    void darkModeChanged();
    void languageChanged();

private:
    bool m_darkMode = true;
    QString m_language = QStringLiteral("system");
};
