#pragma once

#include <QObject>

class WindowsInstallerTest : public QObject
{
    Q_OBJECT

private slots:
    void acceptsValidArguments();
    void rejectsIncorrectArgumentCount();
    void rejectsInvalidProcessId();
    void rejectsMissingArchive();
    void rejectsMissingApplication();

    void acceptsSafeArchivePaths();
    void rejectsAbsoluteArchivePaths();
    void rejectsParentDirectoryTraversal();
    void rejectsWindowsDrivePaths();
    void rejectsReservedDeviceNames();
    void rejectsTrailingDotsAndSpaces();

    void acceptsValidArchivePathLists();
    void rejectsDuplicateArchivePaths();
    void rejectsFileDirectoryConflicts();
    void rejectsFilesWithChildren();
    void rejectsMismatchedPathLists();

    void acceptsWindowsArchiveEntryType();
    void acceptsUnixRegularFile();
    void acceptsUnixDirectory();
    void rejectsUnixSymbolicLink();
    void rejectsUnsupportedArchivePlatform();

    void extractsValidArchive();
    void extractsNestedDirectories();
    void rejectsCorruptedArchive();
    void rejectsArchiveWithDuplicateEntries();
    void rejectsArchiveWithParentDirectoryTraversal();
    void rejectsArchiveWithAbsolutePath();
    void rejectsArchiveWithTooManyEntries();
    void rejectsArchiveWithOversizedFile();

    void rejectsRestartWhenApplicationDoesNotExist();
    void restartsApplication();
};