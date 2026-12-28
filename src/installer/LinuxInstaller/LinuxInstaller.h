#pragma once

#include <QString>
#include <QStringList>

class LinuxInstaller
{
public:
    int run(int argc, char *argv[]);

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

    bool restartApplication(const QString &appImagePath) const;
};
