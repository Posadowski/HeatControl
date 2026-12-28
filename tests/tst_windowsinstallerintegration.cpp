#include "tst_windowsinstallerintegration.h"

#include "WindowsInstaller.h"
#include "src/installer/common/UpdateTransaction.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QElapsedTimer>
#include <QProcess>
#include <QtTest/QTest>
#include <QtTest/QSignalSpy>

#include <windows.h>

#include <miniz.h>

namespace
{

bool writeFile(const QString &filePath, const QByteArray &contents)
{
    const QFileInfo fileInfo(filePath);

    if (!QDir().mkpath(fileInfo.absolutePath())) {
        return false;
    }

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    return file.write(contents) == contents.size();
}

QByteArray readFile(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    return file.readAll();
}

bool createZipArchive(
    const QString &archivePath,
    const QStringList &entryNames,
    const QList<QByteArray> &contents
    )
{
    if (entryNames.size() != contents.size()) {
        return false;
    }

    mz_zip_archive archive = {};

    const QByteArray encodedPath = QFile::encodeName(archivePath);

    if (!mz_zip_writer_init_file(
            &archive,
            encodedPath.constData(),
            0)) {
        return false;
    }

    bool success = true;

    for (qsizetype i = 0; i < entryNames.size(); ++i) {
        const QByteArray entryName = entryNames.at(i).toUtf8();
        const QByteArray &entryContents = contents.at(i);

        if (!mz_zip_writer_add_mem(
                &archive,
                entryName.constData(),
                entryContents.constData(),
                static_cast<size_t>(entryContents.size()),
                MZ_DEFAULT_COMPRESSION)) {
            success = false;
            break;
        }
    }

    if (!mz_zip_writer_finalize_archive(&archive)) {
        success = false;
    }

    if (!mz_zip_writer_end(&archive)) {
        success = false;
    }

    return success;
}

} // namespace

class RestartFailingWindowsInstaller : public WindowsInstaller
{
private:
    bool restartApplication(
        const QString &applicationPath,
        const QStringList &arguments
        ) const override
    {
        Q_UNUSED(applicationPath);
        Q_UNUSED(arguments);

        return false;
    }
};

class RestartSuccessfulWindowsInstaller : public WindowsInstaller
{
private:
    bool restartApplication(
        const QString &applicationPath,
        const QStringList &arguments = {}
        ) const override
    {
        Q_UNUSED(applicationPath);
        Q_UNUSED(arguments);

        return true;
    }
};

class AccessDeniedWindowsInstaller : public WindowsInstaller
{
protected:
    void *openProcess(unsigned long processId) const override
    {
        Q_UNUSED(processId);

        SetLastError(ERROR_ACCESS_DENIED);
        return nullptr;
    }
};

void WindowsInstallerIntegrationTest::installsExtractedUpdate()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";
    const QString extractedDirectory = root + "/extracted";
    const QString backupDirectory = root + "/backup";
    const QString archivePath = root + "/update.zip";

    const QString applicationPath =
        installDirectory + "/HeatControl.exe";

    const QString libraryPath =
        installDirectory + "/Qt6Core.dll";

    const QString unrelatedPath =
        installDirectory + "/user.ini";

    QVERIFY(writeFile(applicationPath, "old application"));
    QVERIFY(writeFile(libraryPath, "old library"));
    QVERIFY(writeFile(unrelatedPath, "user settings"));

    const QStringList entryNames = {
        "HeatControl.exe",
        "Qt6Core.dll",
        "plugins/platforms/qwindows.dll"
    };

    const QList<QByteArray> contents = {
        "new application",
        "new library",
        "new platform plugin"
    };

    QVERIFY(createZipArchive(archivePath, entryNames, contents));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(installer.extractArchive(
        archivePath,
        extractedDirectory,
        extractedFiles));

    QCOMPARE(extractedFiles.size(), 3);

    for (const QString &entryName : entryNames) {
        QVERIFY(extractedFiles.contains(entryName));
    }

    UpdateTransaction transaction;
    QStringList backedUpFiles;

    QVERIFY(transaction.apply(
        extractedDirectory,
        installDirectory,
        backupDirectory,
        extractedFiles,
        &backedUpFiles));

    QCOMPARE(readFile(applicationPath), QByteArray("new application"));
    QCOMPARE(readFile(libraryPath), QByteArray("new library"));

    QCOMPARE(
        readFile(installDirectory + "/plugins/platforms/qwindows.dll"),
        QByteArray("new platform plugin"));

    QCOMPARE(readFile(unrelatedPath), QByteArray("user settings"));

    QVERIFY(backedUpFiles.contains("HeatControl.exe"));
    QVERIFY(backedUpFiles.contains("Qt6Core.dll"));
    QVERIFY(!backedUpFiles.contains("plugins/platforms/qwindows.dll"));
}

void WindowsInstallerIntegrationTest::rollsBackInstalledUpdate()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";
    const QString extractedDirectory = root + "/extracted";
    const QString backupDirectory = root + "/backup";
    const QString archivePath = root + "/update.zip";

    const QString applicationPath =
        installDirectory + "/HeatControl.exe";

    const QString libraryPath =
        installDirectory + "/Qt6Core.dll";

    const QString newPluginPath =
        installDirectory + "/plugins/platforms/qwindows.dll";

    QVERIFY(writeFile(applicationPath, "old application"));
    QVERIFY(writeFile(libraryPath, "old library"));

    const QStringList entryNames = {
        "HeatControl.exe",
        "Qt6Core.dll",
        "plugins/platforms/qwindows.dll"
    };

    const QList<QByteArray> contents = {
        "new application",
        "new library",
        "new platform plugin"
    };

    QVERIFY(createZipArchive(archivePath, entryNames, contents));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(installer.extractArchive(
        archivePath,
        extractedDirectory,
        extractedFiles));

    UpdateTransaction transaction;
    QStringList backedUpFiles;

    QVERIFY(transaction.apply(
        extractedDirectory,
        installDirectory,
        backupDirectory,
        extractedFiles,
        &backedUpFiles));

    QCOMPARE(readFile(applicationPath), QByteArray("new application"));
    QCOMPARE(readFile(libraryPath), QByteArray("new library"));
    QVERIFY(QFileInfo::exists(newPluginPath));

    QVERIFY(transaction.rollback(
        backupDirectory,
        installDirectory,
        backedUpFiles,
        extractedFiles));

    QCOMPARE(readFile(applicationPath), QByteArray("old application"));
    QCOMPARE(readFile(libraryPath), QByteArray("old library"));

    QVERIFY(!QFileInfo::exists(newPluginPath));
}

void WindowsInstallerIntegrationTest::automaticallyRollsBackWhenInstallationFails()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";
    const QString sourceDirectory = root + "/extracted";
    const QString backupDirectory = root + "/backup";

    const QString applicationPath =
        installDirectory + "/HeatControl.exe";

    const QString libraryPath =
        installDirectory + "/Qt6Core.dll";

    const QString newPluginPath =
        installDirectory + "/plugins/platforms/qwindows.dll";

    // Prepare the previous application version.
    QVERIFY(writeFile(applicationPath, "old application"));
    QVERIFY(writeFile(libraryPath, "old library"));

    // Prepare an incomplete update.
    QVERIFY(writeFile(
        sourceDirectory + "/HeatControl.exe",
        "new application"));

    QVERIFY(writeFile(
        sourceDirectory + "/plugins/platforms/qwindows.dll",
        "new platform plugin"));

    // Qt6Core.dll is intentionally missing from the update.

    const QStringList relativePaths = {
        "HeatControl.exe",
        "plugins/platforms/qwindows.dll",
        "Qt6Core.dll"
    };

    UpdateTransaction transaction;

    QStringList backedUpFiles;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        installDirectory,
        backupDirectory,
        relativePaths,
        &backedUpFiles));

    // The original application files must be restored.
    QCOMPARE(readFile(applicationPath), QByteArray("old application"));
    QCOMPARE(readFile(libraryPath), QByteArray("old library"));

    // The newly installed plugin must be removed.
    QVERIFY(!QFileInfo::exists(newPluginPath));
}

void WindowsInstallerIntegrationTest::rollsBackWhenApplicationRestartFails()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";
    const QString binaryDirectory = installDirectory + "/bin";

    const QString applicationPath =
        binaryDirectory + "/HeatControl.exe";

    const QString libraryPath =
        binaryDirectory + "/Qt6Core.dll";

    const QString userFilePath =
        installDirectory + "/config/user-settings.ini";

    const QString newPluginPath =
        installDirectory + "/plugins/platforms/qwindows.dll";

    const QString archivePath = root + "/update.zip";

    const QByteArray oldApplication = "old application";
    const QByteArray oldLibrary = "old library";
    const QByteArray userSettings = "user configuration";

    const QByteArray newApplication = "new application";
    const QByteArray newLibrary = "new library";
    const QByteArray newPlugin = "new platform plugin";

    // Prepare the previous application version.
    QVERIFY(writeFile(applicationPath, oldApplication));
    QVERIFY(writeFile(libraryPath, oldLibrary));
    QVERIFY(writeFile(userFilePath, userSettings));

    // Create an update containing replacement and new files.
    QVERIFY(createZipArchive(
        archivePath,
        {
            "bin/HeatControl.exe",
            "bin/Qt6Core.dll",
            "plugins/platforms/qwindows.dll"
        },
        {
            newApplication,
            newLibrary,
            newPlugin
        }));

    // Use an invalid process ID to simulate an already terminated process.
    QByteArray programName = "HeatControlUpdater";
    QByteArray processId = "4294967295";
    QByteArray encodedArchivePath = QFile::encodeName(archivePath);
    QByteArray encodedApplicationPath = QFile::encodeName(applicationPath);

    char *arguments[] = {
        programName.data(),
        processId.data(),
        encodedArchivePath.data(),
        encodedApplicationPath.data()
    };

    RestartFailingWindowsInstaller installer;

    const int result = installer.run(4, arguments);

    // Restart must fail, but rollback must succeed.
    QCOMPARE(result, 7);

    // Previous application files must be restored.
    QCOMPARE(readFile(applicationPath), oldApplication);
    QCOMPARE(readFile(libraryPath), oldLibrary);

    // The newly installed plugin must be removed.
    QVERIFY(!QFileInfo::exists(newPluginPath));

    // Existing user configuration must remain unchanged.
    QCOMPARE(readFile(userFilePath), userSettings);
}

void WindowsInstallerIntegrationTest::rejectsInvalidArchive()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();
    const QString installDirectory = root + "/install";
    const QString binaryDirectory = installDirectory + "/bin";

    const QString applicationPath =
        binaryDirectory + "/HeatControl.exe";

    const QString archivePath = root + "/update.zip";

    const QByteArray originalApplication = "old application";

    QVERIFY(writeFile(applicationPath, originalApplication));

    // Create an invalid ZIP archive.
    QVERIFY(writeFile(
        archivePath,
        QByteArrayLiteral("This is not a ZIP archive")
        ));

    // Use an invalid process ID to simulate an already terminated process.
    QByteArray programName = "HeatControlUpdater";
    QByteArray processId = "4294967295";
    QByteArray encodedArchivePath = QFile::encodeName(archivePath);
    QByteArray encodedApplicationPath = QFile::encodeName(applicationPath);

    char *arguments[] = {
        programName.data(),
        processId.data(),
        encodedArchivePath.data(),
        encodedApplicationPath.data()
    };

    WindowsInstaller installer;

    const int result = installer.run(4, arguments);

    QCOMPARE(result, 4);

    // The original application must remain unchanged.
    QCOMPARE(readFile(applicationPath), originalApplication);
}

void WindowsInstallerIntegrationTest::rejectsUnsafeArchiveEntries()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString root = temporaryDirectory.path();

    const QStringList unsafeEntries = {
        "../outside.txt",
        "C:/outside.txt",
        "CON.txt"
    };

    WindowsInstaller installer;

    for (qsizetype i = 0; i < unsafeEntries.size(); ++i) {
        const QString archivePath =
            root + QStringLiteral("/unsafe-%1.zip").arg(i);

        const QString extractedDirectory =
            root + QStringLiteral("/extracted-%1").arg(i);

        QVERIFY(createZipArchive(
            archivePath,
            {unsafeEntries.at(i)},
            {QByteArrayLiteral("malicious content")}
            ));

        QStringList extractedFiles;

        QVERIFY(!installer.extractArchive(
            archivePath,
            extractedDirectory,
            extractedFiles
            ));

        QVERIFY(extractedFiles.isEmpty());

        // No files must be extracted after validation failure.
        QVERIFY(!QFileInfo::exists(extractedDirectory));

        // The traversal entry must not create a file outside the destination.
        QVERIFY(!QFileInfo::exists(root + "/outside.txt"));
    }
}

void WindowsInstallerIntegrationTest::waitsForApplicationToExit()
{
    QProcess process;

    process.start(
        QCoreApplication::applicationFilePath(),
        {QStringLiteral("--process-helper")}
        );

    QVERIFY2(
        process.waitForStarted(5000),
        qPrintable(process.errorString())
        );

    const qint64 processId = process.processId();

    QVERIFY(processId > 0);

    WindowsInstaller installer;

    QElapsedTimer timer;
    timer.start();

    const bool result = installer.waitForProcess(
        static_cast<unsigned long>(processId)
        );

    const qint64 elapsed = timer.elapsed();

    QVERIFY(result);

    QVERIFY2(
        elapsed >= 500,
        qPrintable(
            QStringLiteral(
                "Installer did not wait long enough: %1 ms"
                ).arg(elapsed)
            )
        );

    QVERIFY(process.waitForFinished(5000));

    QCOMPARE(process.exitStatus(), QProcess::NormalExit);
    QCOMPARE(process.exitCode(), 0);
}

void WindowsInstallerIntegrationTest::rejectsProcessAccessFailure()
{
    AccessDeniedWindowsInstaller installer;

    const bool result = installer.waitForProcess(12345);

    QVERIFY2(
        !result,
        "Installer should reject a process access failure."
        );
}

void WindowsInstallerIntegrationTest::doesNotOverwriteFilesOutsideInstallationDirectory()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString installationDirectory =
        temporaryDirectory.filePath("install");

    const QString applicationDirectory =
        installationDirectory + "/bin";

    const QString applicationPath =
        applicationDirectory + "/HeatControl.exe";

    const QString outsideFilePath =
        temporaryDirectory.filePath("outside.txt");

    const QString archivePath =
        temporaryDirectory.filePath("malicious.zip");

    QVERIFY(writeFile(
        applicationPath,
        QByteArray("original application")
        ));

    QVERIFY(writeFile(
        outsideFilePath,
        QByteArray("original outside file")
        ));

    const QString archiveEntry =
        QDir::fromNativeSeparators(outsideFilePath);

    QVERIFY(createZipArchive(
        archivePath,
        {archiveEntry},
        {QByteArray("malicious content")}
        ));

    char applicationName[] = "HeatControlUpdater";
    char processId[] = "4294967295";

    const QByteArray archivePathBytes = archivePath.toLocal8Bit();
    const QByteArray applicationPathBytes = applicationPath.toLocal8Bit();

    char *arguments[] = {
        applicationName,
        processId,
        const_cast<char *>(archivePathBytes.constData()),
        const_cast<char *>(applicationPathBytes.constData())
    };

    WindowsInstaller installer;

    const int result = installer.run(4, arguments);

    QCOMPARE(result, 4);

    QCOMPARE(
        readFile(applicationPath),
        QByteArray("original application")
        );

    QCOMPARE(
        readFile(outsideFilePath),
        QByteArray("original outside file")
        );
}

void WindowsInstallerIntegrationTest::preservesExistingUserFiles()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString installationDirectory =
        temporaryDirectory.filePath("install");

    const QString applicationDirectory =
        installationDirectory + "/bin";

    const QString applicationPath =
        applicationDirectory + "/HeatControl.exe";

    const QString userFilePath =
        installationDirectory + "/config/user-settings.ini";

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    QVERIFY(writeFile(
        applicationPath,
        QByteArray("old application")
        ));

    QVERIFY(writeFile(
        userFilePath,
        QByteArray("user configuration")
        ));

    QVERIFY(createZipArchive(
        archivePath,
        {
            "bin/HeatControl.exe",
            "bin/new-library.dll"
        },
        {
            QByteArray("new application"),
            QByteArray("new library")
        }
        ));

    char applicationName[] = "HeatControlUpdater";
    char processId[] = "4294967295";

    const QByteArray archivePathBytes = archivePath.toLocal8Bit();
    const QByteArray applicationPathBytes = applicationPath.toLocal8Bit();

    char *arguments[] = {
        applicationName,
        processId,
        const_cast<char *>(archivePathBytes.constData()),
        const_cast<char *>(applicationPathBytes.constData())
    };

    RestartSuccessfulWindowsInstaller installer;

    const int result = installer.run(4, arguments);

    QCOMPARE(result, 0);

    QCOMPARE(
        readFile(applicationPath),
        QByteArray("new application")
        );

    QCOMPARE(
        readFile(installationDirectory + "/bin/new-library.dll"),
        QByteArray("new library")
        );

    QCOMPARE(
        readFile(userFilePath),
        QByteArray("user configuration")
        );
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);

    if (app.arguments().contains(QStringLiteral("--process-helper"))) {
        QThread::msleep(1000);
        return 0;
    }

    WindowsInstallerIntegrationTest test;
    return QTest::qExec(&test, argc, argv);
}
