#pragma once

#include <QObject>

class WindowsInstallerIntegrationTest : public QObject
{
    Q_OBJECT

private slots:
    void installsExtractedUpdate();
    void rollsBackInstalledUpdate();
    void automaticallyRollsBackWhenInstallationFails();
    void rollsBackWhenApplicationRestartFails();
};