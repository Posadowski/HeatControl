#pragma once

#include <QObject>

class LinuxUpdateIntegrationTest : public QObject
{
    Q_OBJECT

private slots:
    void installsUpdatedAppImage();
    void rollsBackWhenApplicationRestartFails();
    void rejectsInvalidDownloadedAppImage();
    void rejectsInvalidProcessId();
    void waitsForApplicationToExit();
    void preservesExistingUserFiles();
    void doesNotOverwriteFilesOutsideInstallationDirectory();
};
