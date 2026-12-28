#include "tst_linuxupdateintegration.h"

#include "../src/installer/LinuxInstaller/LinuxInstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileDevice>
#include <QFileInfo>
#include <QProcess>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest/QTest>

namespace
{

bool writeFile(
    const QString &filePath,
    const QByteArray &contents,
    bool executable = false
    )
{
    const QFileInfo fileInfo(filePath);

    if (!QDir().mkpath(fileInfo.absolutePath())) {
        return false;
    }

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    if (file.write(contents) != contents.size()) {
        return false;
    }

    file.close();

    if (executable) {
        const QFileDevice::Permissions permissions =
            QFileInfo(filePath).permissions()
            | QFileDevice::ExeOwner;

        if (!QFile::setPermissions(filePath, permissions)) {
            return false;
        }
    }

    return true;
}

QByteArray readFile(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    return file.readAll();
}

bool startProcessHelper(qint64 &processId)
{
    return QProcess::startDetached(
        QCoreApplication::applicationFilePath(),
        {QStringLiteral("--process-helper")},
        QCoreApplication::applicationDirPath(),
        &processId
        );
}

int runInstaller(
    LinuxInstaller &installer,
    const QString &processId,
    const QString &downloadedPath,
    const QString &installedPath
    )
{
    QByteArray programName = "HeatControlLinuxUpdater";
    QByteArray encodedProcessId = processId.toLocal8Bit();
    QByteArray encodedDownloadedPath = QFile::encodeName(downloadedPath);
    QByteArray encodedInstalledPath = QFile::encodeName(installedPath);

    char *arguments[] = {
        programName.data(),
        encodedProcessId.data(),
        encodedDownloadedPath.data(),
        encodedInstalledPath.data()
    };

    return installer.run(4, arguments);
}

bool createProcessHelper(qint64 &processId)
{
    if (!startProcessHelper(processId)) {
        return false;
    }

    return processId > 0;
}

} // namespace

class RestartFailingLinuxInstaller : public LinuxInstaller
{
protected:
    bool restartApplication(
        const QString &appImagePath
        ) const override
    {
        Q_UNUSED(appImagePath);

        return false;
    }
};

class RestartSuccessfulLinuxInstaller : public LinuxInstaller
{
protected:
    bool restartApplication(
        const QString &appImagePath
        ) const override
    {
        Q_UNUSED(appImagePath);

        return true;
    }
};

void LinuxUpdateIntegrationTest::installsUpdatedAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";

    const QString installedPath =
        installDirectory + "/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    const QByteArray oldApplication = "old application";
    const QByteArray newApplication = "new application";

    QVERIFY(writeFile(installedPath, oldApplication, true));
    QVERIFY(writeFile(downloadedPath, newApplication));

    qint64 processId = 0;
    QVERIFY(createProcessHelper(processId));

    RestartSuccessfulLinuxInstaller installer;

    const int result = runInstaller(
        installer,
        QString::number(processId),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 0);

    QCOMPARE(readFile(installedPath), newApplication);

    QVERIFY(QFileInfo(installedPath).isExecutable());
}

void LinuxUpdateIntegrationTest::rollsBackWhenApplicationRestartFails()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";

    const QString installedPath =
        installDirectory + "/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    const QByteArray oldApplication = "old application";
    const QByteArray newApplication = "new application";

    QVERIFY(writeFile(installedPath, oldApplication, true));
    QVERIFY(writeFile(downloadedPath, newApplication));

    qint64 processId = 0;
    QVERIFY(createProcessHelper(processId));

    RestartFailingLinuxInstaller installer;

    const int result = runInstaller(
        installer,
        QString::number(processId),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 1);

    QCOMPARE(readFile(installedPath), oldApplication);

    QVERIFY(QFileInfo(installedPath).isExecutable());
}

void LinuxUpdateIntegrationTest::rejectsInvalidDownloadedAppImage()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();

    const QString installedPath =
        root + "/install/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/missing/HeatControl.AppImage";

    const QByteArray originalApplication = "old application";

    QVERIFY(writeFile(installedPath, originalApplication, true));

    LinuxInstaller installer;

    const int result = runInstaller(
        installer,
        "1",
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 1);

    QCOMPARE(readFile(installedPath), originalApplication);
}

void LinuxUpdateIntegrationTest::rejectsInvalidProcessId()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();

    const QString installedPath =
        root + "/install/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    QVERIFY(writeFile(installedPath, "old application", true));
    QVERIFY(writeFile(downloadedPath, "new application"));

    LinuxInstaller installer;

    const QStringList invalidProcessIds = {
        "0",
        "-1",
        "abc",
        "999999999999999999999999999"
    };

    for (const QString &processId : invalidProcessIds) {
        const int result = runInstaller(
            installer,
            processId,
            downloadedPath,
            installedPath
            );

        QCOMPARE(result, 1);

        QCOMPARE(
            readFile(installedPath),
            QByteArray("old application")
            );
    }
}

void LinuxUpdateIntegrationTest::waitsForApplicationToExit()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();

    const QString installedPath =
        root + "/install/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    QVERIFY(writeFile(installedPath, "old application", true));
    QVERIFY(writeFile(downloadedPath, "new application"));

    qint64 processId = 0;
    QVERIFY(createProcessHelper(processId));

    RestartSuccessfulLinuxInstaller installer;

    QElapsedTimer timer;
    timer.start();

    const int result = runInstaller(
        installer,
        QString::number(processId),
        downloadedPath,
        installedPath
        );

    const qint64 elapsed = timer.elapsed();

    QCOMPARE(result, 0);

    QVERIFY2(
        elapsed >= 800,
        qPrintable(
            QStringLiteral(
                "Installer did not wait long enough: %1 ms"
                ).arg(elapsed)
            )
        );

    QCOMPARE(readFile(installedPath), QByteArray("new application"));
}

void LinuxUpdateIntegrationTest::preservesExistingUserFiles()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";

    const QString installedPath =
        installDirectory + "/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    const QString userFilePath =
        installDirectory + "/config/user-settings.ini";

    const QByteArray oldApplication = "old application";
    const QByteArray newApplication = "new application";
    const QByteArray userSettings = "user configuration";

    QVERIFY(writeFile(installedPath, oldApplication, true));
    QVERIFY(writeFile(downloadedPath, newApplication));
    QVERIFY(writeFile(userFilePath, userSettings));

    qint64 processId = 0;
    QVERIFY(createProcessHelper(processId));

    RestartSuccessfulLinuxInstaller installer;

    const int result = runInstaller(
        installer,
        QString::number(processId),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 0);

    QCOMPARE(readFile(installedPath), newApplication);
    QCOMPARE(readFile(userFilePath), userSettings);
}

void LinuxUpdateIntegrationTest::doesNotOverwriteFilesOutsideInstallationDirectory()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();

    const QString installDirectory = root + "/install";

    const QString installedPath =
        installDirectory + "/HeatControl.AppImage";

    const QString downloadedPath =
        root + "/download/HeatControl.AppImage";

    const QString outsideFilePath =
        root + "/outside.txt";

    const QByteArray originalApplication = "old application";
    const QByteArray newApplication = "new application";
    const QByteArray outsideContents = "original outside file";

    QVERIFY(writeFile(installedPath, originalApplication, true));
    QVERIFY(writeFile(downloadedPath, newApplication));
    QVERIFY(writeFile(outsideFilePath, outsideContents));

    qint64 processId = 0;
    QVERIFY(createProcessHelper(processId));

    RestartSuccessfulLinuxInstaller installer;

    const int result = runInstaller(
        installer,
        QString::number(processId),
        downloadedPath,
        installedPath
        );

    QCOMPARE(result, 0);

    QCOMPARE(readFile(installedPath), newApplication);
    QCOMPARE(readFile(outsideFilePath), outsideContents);
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (app.arguments().contains(QStringLiteral("--process-helper"))) {
        QThread::msleep(1000);
        return 0;
    }

    LinuxUpdateIntegrationTest test;
    return QTest::qExec(&test, argc, argv);
}
