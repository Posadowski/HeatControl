
#include "tst_linuxinstaller.h"

#include "../src/installer/LinuxInstaller/LinuxInstaller.h"

#include <limits>
#include <sys/types.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QTest>

namespace
{
bool createFile(
    const QString &path,
    const QByteArray &content,
    bool executable = false
    )
{
    QFile file(path);

    if (!file.open(QIODevice::WriteOnly))
        return false;

    if (file.write(content) != content.size())
        return false;

    file.close();

    QFileDevice::Permissions permissions =
        QFileDevice::ReadOwner
        | QFileDevice::WriteOwner;

    if (executable)
        permissions |= QFileDevice::ExeOwner;

    return QFile::setPermissions(path, permissions);
}

QByteArray readFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly))
        return {};

    return file.readAll();
}

QString nonexistentProcessId()
{
    return QString::number(
        std::numeric_limits<pid_t>::max()
        );
}

class TestLinuxInstaller : public LinuxInstaller
{
public:
    bool restartResult = true;

protected:
    bool restartApplication(
        const QString &appImagePath
        ) const override
    {
        Q_UNUSED(appImagePath);
        return restartResult;
    }
};

int runInstaller(
    LinuxInstaller &installer,
    const QString &processId,
    const QString &downloadedPath,
    const QString &installedPath
    )
{
    QByteArray program = "HeatControlLinuxUpdater";
    QByteArray pid = processId.toLocal8Bit();
    QByteArray downloaded = downloadedPath.toLocal8Bit();
    QByteArray installed = installedPath.toLocal8Bit();

    char *arguments[] = {
        program.data(),
        pid.data(),
        downloaded.data(),
        installed.data()
    };

    return installer.run(4, arguments);
}
}

void LinuxInstallerTest::validatesArguments()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString installedPath =
        temporaryDirectory.filePath("installed.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(installedPath, "old version", true));

    LinuxInstaller installer;

    unsigned long processId = 0;
    QString downloaded;
    QString installed;

    const QStringList arguments = {
        "HeatControlLinuxUpdater",
        nonexistentProcessId(),
        downloadedPath,
        installedPath
    };

    QVERIFY(installer.validateArguments(
        arguments,
        processId,
        downloaded,
        installed
        ));

    QCOMPARE(
        processId,
        static_cast<unsigned long>(
            std::numeric_limits<pid_t>::max()
            )
        );

    QCOMPARE(downloaded, downloadedPath);
    QCOMPARE(installed, installedPath);
}

void LinuxInstallerTest::rejectsInvalidArguments()
{
    LinuxInstaller installer;

    unsigned long processId = 0;
    QString downloaded;
    QString installed;

    QVERIFY(!installer.validateArguments(
        {},
        processId,
        downloaded,
        installed
        ));

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            "0",
            "/tmp/downloaded.AppImage",
            "/tmp/installed.AppImage"
        },
        processId,
        downloaded,
        installed
        ));

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            "invalid",
            "/tmp/downloaded.AppImage",
            "/tmp/installed.AppImage"
        },
        processId,
        downloaded,
        installed
        ));

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            "123",
            "/tmp/downloaded.AppImage"
        },
        processId,
        downloaded,
        installed
        ));
}

void LinuxInstallerTest::validatesDownloadedAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path =
        temporaryDirectory.filePath("downloaded.AppImage");

    QVERIFY(createFile(path, "downloaded"));

    LinuxInstaller installer;

    QVERIFY(installer.validateAppImagePath(path, false));
}

void LinuxInstallerTest::validatesInstalledAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path =
        temporaryDirectory.filePath("installed.AppImage");

    QVERIFY(createFile(path, "installed", true));

    LinuxInstaller installer;

    QVERIFY(installer.validateAppImagePath(path, true));
}

void LinuxInstallerTest::rejectsInvalidAppImagePaths()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    LinuxInstaller installer;

    QVERIFY(!installer.validateAppImagePath({}, false));

    QVERIFY(!installer.validateAppImagePath(
        "relative.AppImage",
        false
        ));

    QVERIFY(!installer.validateAppImagePath(
        temporaryDirectory.filePath("missing.AppImage"),
        false
        ));

    const QString directoryPath =
        temporaryDirectory.filePath("directory");

    QVERIFY(QDir().mkpath(directoryPath));

    QVERIFY(!installer.validateAppImagePath(
        directoryPath,
        false
        ));

    const QString nonExecutablePath =
        temporaryDirectory.filePath("non-executable.AppImage");

    QVERIFY(createFile(nonExecutablePath, "data", false));

    QVERIFY(!installer.validateAppImagePath(
        nonExecutablePath,
        true
        ));

    const QString targetPath =
        temporaryDirectory.filePath("target.AppImage");

    const QString linkPath =
        temporaryDirectory.filePath("link.AppImage");

    QVERIFY(createFile(targetPath, "target", true));

    if (QFile::link(targetPath, linkPath)) {
        QVERIFY(!installer.validateAppImagePath(
            linkPath,
            false
            ));
    }
}

void LinuxInstallerTest::rejectsSameAppImagePaths()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString path =
        temporaryDirectory.filePath("application.AppImage");

    QVERIFY(createFile(path, "application", true));

    LinuxInstaller installer;

    unsigned long processId = 0;
    QString downloaded;
    QString installed;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            nonexistentProcessId(),
            path,
            path
        },
        processId,
        downloaded,
        installed
        ));
}

void LinuxInstallerTest::waitsForApplicationToExit()
{
    LinuxInstaller installer;

    QElapsedTimer timer;
    timer.start();

    QVERIFY(installer.waitForProcess(
        static_cast<unsigned long>(
            std::numeric_limits<pid_t>::max()
            )
        ));

    QVERIFY(timer.elapsed() < 1000);
}

void LinuxInstallerTest::rejectsProcessAccessFailure()
{
    LinuxInstaller installer;

    QVERIFY(!installer.waitForProcess(0));
}

void LinuxInstallerTest::installsUpdateSuccessfully()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString installedDirectory =
        temporaryDirectory.filePath("installation");

    QVERIFY(QDir().mkpath(installedDirectory));

    const QString installedPath =
        QDir(installedDirectory).filePath("HeatControl.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(installedPath, "old version", true));

    TestLinuxInstaller installer;
    installer.restartResult = true;

    const int result = runInstaller(
        installer,
        nonexistentProcessId(),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 0);
    QCOMPARE(readFile(installedPath), QByteArray("new version"));

    QVERIFY(QFileInfo(installedPath).isExecutable());
}

void LinuxInstallerTest::rollsBackWhenApplicationRestartFails()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString installedDirectory =
        temporaryDirectory.filePath("installation");

    QVERIFY(QDir().mkpath(installedDirectory));

    const QString installedPath =
        QDir(installedDirectory).filePath("HeatControl.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(installedPath, "old version", true));

    TestLinuxInstaller installer;
    installer.restartResult = false;

    const int result = runInstaller(
        installer,
        nonexistentProcessId(),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 1);
    QCOMPARE(readFile(installedPath), QByteArray("old version"));

    QVERIFY(QFileInfo(installedPath).isExecutable());
}

void LinuxInstallerTest::rejectsInvalidDownloadedAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("missing.AppImage");

    const QString installedPath =
        temporaryDirectory.filePath("installed.AppImage");

    QVERIFY(createFile(installedPath, "old version", true));

    LinuxInstaller installer;

    unsigned long processId = 0;
    QString downloaded;
    QString installed;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            nonexistentProcessId(),
            downloadedPath,
            installedPath
        },
        processId,
        downloaded,
        installed
        ));
}

void LinuxInstallerTest::preservesExistingAppImageOnFailure()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString installedDirectory =
        temporaryDirectory.filePath("installation");

    QVERIFY(QDir().mkpath(installedDirectory));

    const QString installedPath =
        QDir(installedDirectory).filePath("HeatControl.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(installedPath, "old version", true));

    TestLinuxInstaller installer;
    installer.restartResult = false;

    const int result = runInstaller(
        installer,
        nonexistentProcessId(),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 1);
    QCOMPARE(readFile(installedPath), QByteArray("old version"));
}


void LinuxInstallerTest::rejectsNonWritableInstallationDirectory()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString installedDirectory =
        temporaryDirectory.filePath("installation");

    QVERIFY(QDir().mkpath(installedDirectory));

    const QString installedPath =
        QDir(installedDirectory).filePath("HeatControl.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(installedPath, "old version", true));

    const QFileDevice::Permissions originalPermissions =
        QFileInfo(installedDirectory).permissions();

    const QFileDevice::Permissions readOnlyPermissions =
        QFileDevice::ReadOwner
        | QFileDevice::ExeOwner;

    QVERIFY(QFile::setPermissions(
        installedDirectory,
        readOnlyPermissions
        ));

    const QFileInfo readOnlyDirectory(installedDirectory);

    if (readOnlyDirectory.isWritable()) {
        QFile::setPermissions(
            installedDirectory,
            originalPermissions
            );

        QSKIP("Cannot test a non-writable directory with current permissions.");
    }

    TestLinuxInstaller installer;

    const int result = runInstaller(
        installer,
        nonexistentProcessId(),
        downloadedPath,
        installedPath
        );

    QVERIFY(QFile::setPermissions(
        installedDirectory,
        originalPermissions
        ));

    QCOMPARE(result, 1);
    QCOMPARE(readFile(installedPath), QByteArray("old version"));

    QVERIFY(QFileInfo(installedPath).isExecutable());
}

void LinuxInstallerTest::rejectsSymbolicLinkAsInstalledAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString downloadedPath =
        temporaryDirectory.filePath("downloaded.AppImage");

    const QString targetPath =
        temporaryDirectory.filePath("real.AppImage");

    const QString linkPath =
        temporaryDirectory.filePath("installed.AppImage");

    QVERIFY(createFile(downloadedPath, "new version"));
    QVERIFY(createFile(targetPath, "old version", true));

    QVERIFY(QFile::link(targetPath, linkPath));

    QVERIFY(QFileInfo(linkPath).isSymLink());

    LinuxInstaller installer;

    unsigned long processId = 0;
    QString downloaded;
    QString installed;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlLinuxUpdater",
            nonexistentProcessId(),
            downloadedPath,
            linkPath
        },
        processId,
        downloaded,
        installed
        ));

    QCOMPARE(readFile(targetPath), QByteArray("old version"));
    QVERIFY(QFileInfo(targetPath).isExecutable());
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    LinuxInstallerTest test;
    return QTest::qExec(&test, argc, argv);
}
