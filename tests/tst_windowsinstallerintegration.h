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
    void rejectsInvalidArchive();
    void rejectsUnsafeArchiveEntries();
    void waitsForApplicationToExit();
    void rejectsProcessAccessFailure();
    void doesNotOverwriteFilesOutsideInstallationDirectory();
    void preservesExistingUserFiles();
};