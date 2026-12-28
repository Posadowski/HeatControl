#include "tst_windowsinstallerintegration.h"

#include "WindowsInstaller.h"
#include "src/installer/common/UpdateTransaction.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest/QTest>
#include <QtTest/QSignalSpy>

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
    const QString archivePath = root + "/update.zip";

    const QString applicationPath =
        binaryDirectory + "/HeatControl.exe";

    const QByteArray oldApplication = "old application";
    const QByteArray newApplication = "new application";

    // Prepare the previous application version.
    QVERIFY(writeFile(applicationPath, oldApplication));

    // Create an update containing a replacement executable.
    QVERIFY(createZipArchive(
        archivePath,
        {"bin/HeatControl.exe"},
        {newApplication}));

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

    // The previous application executable must be restored.
    QCOMPARE(readFile(applicationPath), oldApplication);
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    WindowsInstallerIntegrationTest test;
    return QTest::qExec(&test, argc, argv);
}
