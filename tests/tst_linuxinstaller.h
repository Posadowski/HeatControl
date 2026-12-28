#pragma once

#include <QObject>

class LinuxInstallerTest : public QObject
{
    Q_OBJECT

private slots:
    void validatesArguments();
    void rejectsInvalidArguments();
    void validatesDownloadedAppImage();
    void validatesInstalledAppImage();
    void rejectsInvalidAppImagePaths();
    void rejectsSameAppImagePaths();
    void waitsForApplicationToExit();
    void rejectsProcessAccessFailure();
    void installsUpdateSuccessfully();
    void rollsBackWhenApplicationRestartFails();
    void rejectsInvalidDownloadedAppImage();
    void preservesExistingAppImageOnFailure();
    void rejectsNonWritableInstallationDirectory();
    void rejectsSymbolicLinkAsInstalledAppImage();
};
