#pragma once

#include <QObject>

class UpdateTransactionTest : public QObject
{
    Q_OBJECT

private slots:
    void installsFilesAndPreservesUnrelatedFiles();
    void rollsBackPartialInstallation();
    void failsWhenBackupCannotBeCreated();
    void succeedsWithEmptyFileList();
    void rollsBackAfterSuccessfulInstallation();
    void preservesFilePermissions();

    void acceptsValidRelativePaths();
    void rejectsUnsafeRelativePaths();
    void rejectsPathsWithEmptyComponents();

    void rejectsSymbolicLinkInSourceDirectory();
    void rejectsSymbolicLinkInDestinationDirectory();
    void rejectsSymbolicLinkInBackupDirectory();
    void rejectsSymbolicLinkAsSourceRoot();
    void rejectsSymbolicLinkAsDestinationRoot();
};