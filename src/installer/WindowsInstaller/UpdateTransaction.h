
#pragma once

#include <QString>
#include <QStringList>

class UpdateTransaction
{
public:
    static bool isValidRelativePath(const QString &relativePath);

    bool apply(
        const QString &sourceDirectory,
        const QString &destinationDirectory,
        const QString &backupDirectory,
        const QStringList &relativePaths,
        QStringList *backedUpFiles = nullptr
        ) const;

    bool rollback(
        const QString &backupDirectory,
        const QString &destinationDirectory,
        const QStringList &backedUpFiles,
        const QStringList &installedFiles
        ) const;

private:
    bool containsSymbolicLink(
        const QString &rootDirectory,
        const QString &relativePath
        ) const;

    bool copyFile(
        const QString &sourcePath,
        const QString &destinationPath
        ) const;

    bool createBackup(
        const QString &sourceDirectory,
        const QString &backupDirectory,
        const QStringList &relativePaths,
        QStringList &backedUpFiles
        ) const;

    bool installFiles(
        const QString &sourceDirectory,
        const QString &destinationDirectory,
        const QStringList &relativePaths
        ) const;

    bool restoreBackup(
        const QString &backupDirectory,
        const QString &destinationDirectory,
        const QStringList &backedUpFiles,
        const QStringList &installedFiles
        ) const;
};
