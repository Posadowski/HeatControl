#pragma once

#include <QString>
#include <QStringList>
#include <QList>

#include <miniz.h>

class WindowsInstaller
{
    friend class WindowsInstallerTest;
    friend class WindowsInstallerIntegrationTest;

public:
    virtual ~WindowsInstaller() = default;
    int run(int argc, char *argv[]);

protected:
    virtual void *openProcess(unsigned long processId) const;
private:
    bool waitForProcess(unsigned long processId);

    bool validateArguments(
        const QStringList &arguments,
        unsigned long &processId,
        QString &archivePath,
        QString &applicationPath
        ) const;

    bool validateArchiveEntryType(
        const mz_zip_archive_file_stat &fileStat
        ) const;

    bool extractArchive(
        const QString &archivePath,
        const QString &destinationPath,
        QStringList &extractedFiles
        ) const;

    bool validateArchiveEntryPath(
        const QString &entryPath,
        bool isDirectory,
        QString &relativePath
        ) const;

    bool validateArchivePaths(
        const QStringList &paths,
        const QList<bool> &directories
        ) const;

    virtual bool restartApplication(
        const QString &applicationPath,
        const QStringList &arguments = {}
        ) const;

};