#pragma once

#include <QString>
#include <QStringList>

class LinuxInstallerTest;

class LinuxInstaller
{
    friend class LinuxInstallerTest;

public:
    virtual ~LinuxInstaller() = default;

    int run(int argc, char *argv[]);

protected:
    virtual bool restartApplication(
        const QString &appImagePath
        ) const;

private:
    bool validateArguments(
        const QStringList &arguments,
        unsigned long &processId,
        QString &downloadedAppImagePath,
        QString &installedAppImagePath
        ) const;

    bool waitForProcess(unsigned long processId) const;

    bool validateAppImagePath(
        const QString &path,
        bool requireExecutable
        ) const;
};
