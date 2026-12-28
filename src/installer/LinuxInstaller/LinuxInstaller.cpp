#include "LinuxInstaller.h"
#include "../common/UpdateTransaction.h"

#include <cerrno>
#include <csignal>
#include <limits>
#include <sys/types.h>
#include <unistd.h>

#include <QCoreApplication>
#include <QDebug>
#include <QFileInfo>
#include <QRegularExpression>
#include <QProcess>
#include <QThread>
#include <QElapsedTimer>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

int LinuxInstaller::run(int argc, char *argv[])
{
    QStringList arguments;

    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }

    unsigned long processId = 0;
    QString downloadedAppImagePath;
    QString installedAppImagePath;

    if (!validateArguments(
            arguments,
            processId,
            downloadedAppImagePath,
            installedAppImagePath)) {
        return 1;
    }

    qInfo() << "Waiting for HeatControl to exit...";

    if (!waitForProcess(processId)) {
        qWarning() << "Cannot wait for HeatControl process.";
        return 1;
    }

    const QFileInfo downloadedInfo(downloadedAppImagePath);
    const QFileInfo installedInfo(installedAppImagePath);

    const QString destinationDirectory =
        installedInfo.absolutePath();

    const QString fileName = installedInfo.fileName();

    const QFileInfo destinationDirectoryInfo(destinationDirectory);

    if (!destinationDirectoryInfo.exists()
        || !destinationDirectoryInfo.isDir()
        || !destinationDirectoryInfo.isWritable()) {
        qWarning() << "Installation directory is not writable:"
                   << destinationDirectory;
        return 1;
    }

    // Create a temporary working directory for the update.
    QTemporaryDir workingDirectory(
        QDir::tempPath() + "/HeatControlLinuxUpdater-XXXXXX"
        );

    if (!workingDirectory.isValid()) {
        qWarning() << "Cannot create temporary working directory.";
        return 1;
    }

    const QString sourceDirectory =
        workingDirectory.filePath("source");

    const QString backupDirectory =
        workingDirectory.filePath("backup");

    if (!QDir().mkpath(sourceDirectory)
        || !QDir().mkpath(backupDirectory)) {
        qWarning() << "Cannot create update working directories.";
        return 1;
    }

    // Use the installed AppImage filename in the source directory.
    const QString stagedAppImagePath =
        QDir(sourceDirectory).filePath(fileName);

    if (!QFile::copy(
            downloadedInfo.absoluteFilePath(),
            stagedAppImagePath)) {
        qWarning() << "Cannot stage downloaded AppImage:"
                   << stagedAppImagePath;
        return 1;
    }

    // Ensure the staged AppImage is executable.
    const QFileInfo stagedInfo(stagedAppImagePath);

    const QFileDevice::Permissions permissions =
        stagedInfo.permissions() | QFileDevice::ExeOwner;

    if (!QFile::setPermissions(stagedAppImagePath, permissions)) {
        qWarning() << "Cannot set AppImage executable permission.";
        return 1;
    }

    UpdateTransaction transaction;

    const QStringList relativePaths = {fileName};

    QStringList backedUpFiles;

    qInfo() << "Installing AppImage update...";

    if (!transaction.apply(
            sourceDirectory,
            destinationDirectory,
            backupDirectory,
            relativePaths,
            &backedUpFiles)) {
        qWarning() << "AppImage installation failed.";
        return 1;
    }

    qInfo() << "AppImage update installed successfully.";

    if (!restartApplication(installedAppImagePath)) {
        qWarning() << "Cannot restart updated application.";
        qWarning() << "Rolling back update...";

        if (!transaction.rollback(
                backupDirectory,
                destinationDirectory,
                backedUpFiles,
                relativePaths)) {
            qCritical() << "AppImage rollback failed.";
        }

        return 1;
    }

    qInfo() << "Updated HeatControl started successfully.";

    return 0;
}

bool LinuxInstaller::validateArguments(
    const QStringList &arguments,
    unsigned long &processId,
    QString &downloadedAppImagePath,
    QString &installedAppImagePath
    ) const
{
    if (arguments.size() != 4) {
        qWarning() << "Invalid argument count.";
        return false;
    }

    static const QRegularExpression pidPattern("^[1-9][0-9]*$");

    if (!pidPattern.match(arguments.at(1)).hasMatch()) {
        qWarning() << "Invalid process ID.";
        return false;
    }

    bool conversionOk = false;

    const qulonglong parsedProcessId =
        arguments.at(1).toULongLong(&conversionOk);

    if (!conversionOk
        || parsedProcessId == 0
        || parsedProcessId >
               static_cast<qulonglong>(std::numeric_limits<pid_t>::max())) {
        qWarning() << "Process ID is out of range.";
        return false;
    }

    processId = static_cast<unsigned long>(parsedProcessId);

    downloadedAppImagePath = arguments.at(2);
    installedAppImagePath = arguments.at(3);

    if (!validateAppImagePath(downloadedAppImagePath, false)) {
        qWarning() << "Invalid downloaded AppImage path.";
        return false;
    }

    if (!validateAppImagePath(installedAppImagePath, true)) {
        qWarning() << "Invalid installed AppImage path.";
        return false;
    }

    const QFileInfo downloadedInfo(downloadedAppImagePath);
    const QFileInfo installedInfo(installedAppImagePath);

    if (downloadedInfo.canonicalFilePath()
        == installedInfo.canonicalFilePath()) {
        qWarning() << "Downloaded and installed AppImage paths are identical.";
        return false;
    }

    return true;
}

bool LinuxInstaller::validateAppImagePath(
    const QString &path,
    bool requireExecutable
    ) const
{
    if (path.isEmpty()) {
        return false;
    }

    const QFileInfo info(path);

    if (!info.isAbsolute()) {
        qWarning() << "AppImage path must be absolute:" << path;
        return false;
    }

    if (info.isSymLink()) {
        qWarning() << "AppImage cannot be a symbolic link:" << path;
        return false;
    }

    if (!info.exists() || !info.isFile()) {
        qWarning() << "AppImage file does not exist:" << path;
        return false;
    }

    if (requireExecutable && !info.isExecutable()) {
        qWarning() << "AppImage is not executable:" << path;
        return false;
    }

    if (info.canonicalFilePath().isEmpty()) {
        qWarning() << "Cannot resolve AppImage path:" << path;
        return false;
    }

    return true;
}

bool LinuxInstaller::waitForProcess(unsigned long processId) const
{
    if (processId == 0) {
        return false;
    }

    constexpr int TimeoutMs = 120000;
    constexpr int PollIntervalMs = 100;

    QElapsedTimer timer;
    timer.start();

    while (timer.elapsed() < TimeoutMs) {
        if (::kill(static_cast<pid_t>(processId), 0) == -1) {
            if (errno == ESRCH) {
                return true;
            }

            if (errno != EINTR) {
                qWarning() << "Cannot check process state:"
                           << errno;
                return false;
            }
        }

        QThread::msleep(PollIntervalMs);
    }

    qWarning() << "Timed out waiting for process:" << processId;
    return false;
}

bool LinuxInstaller::restartApplication(
    const QString &appImagePath
    ) const
{
    const QFileInfo info(appImagePath);

    if (!info.exists() || !info.isExecutable()) {
        qWarning() << "Cannot restart application:" << appImagePath;
        return false;
    }

    const bool started = QProcess::startDetached(
        appImagePath,
        QStringList(),
        info.absolutePath()
        );

    if (!started) {
        qWarning() << "Cannot start updated application:"
                   << appImagePath;
        return false;
    }

    return true;
}
