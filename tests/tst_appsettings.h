#pragma once

#include <QObject>

class AppSettingsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanup();

    void defaultDarkMode();
    void restoresSavedDarkMode();
    void savesDarkMode();
    void emitsSignalOnlyWhenChanged();
};