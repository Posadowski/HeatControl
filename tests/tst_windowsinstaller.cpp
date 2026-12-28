#include "tst_windowsinstaller.h"

#include "src/installer/WindowsInstaller/WindowsInstaller.h"

#include <QTemporaryDir>
#include <QFile>
#include <QFileInfo>
#include <QtTest>
#include <QDir>
#include <QFileInfo>
#include <QByteArray>
#include <QProcess>
#include <QCoreApplication>

#include <miniz.h>

namespace
{

QByteArray readFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    return file.readAll();
}

bool createFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    return file.write("test") == 4;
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

    const QByteArray nativePath = QFile::encodeName(archivePath);

    if (!mz_zip_writer_init_file(
            &archive,
            nativePath.constData(),
            0)) {
        return false;
    }

    bool success = true;

    for (qsizetype i = 0; i < entryNames.size(); ++i) {
        const QByteArray entryName = entryNames.at(i).toUtf8();
        const QByteArray content = contents.at(i);

        if (!mz_zip_writer_add_mem(
                &archive,
                entryName.constData(),
                content.constData(),
                static_cast<size_t>(content.size()),
                MZ_BEST_COMPRESSION)) {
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
}

void WindowsInstallerTest::acceptsValidArguments()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    const QString applicationPath =
        temporaryDirectory.filePath("HeatControl.exe");

    QVERIFY(createFile(archivePath));
    QVERIFY(createFile(applicationPath));

    WindowsInstaller installer;

    unsigned long processId = 0;
    QString parsedArchivePath;
    QString parsedApplicationPath;

    const bool result = installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "1234",
            archivePath,
            applicationPath
        },
        processId,
        parsedArchivePath,
        parsedApplicationPath
        );

    QVERIFY(result);
    QCOMPARE(processId, 1234UL);
    QCOMPARE(parsedArchivePath, QDir::cleanPath(archivePath));
    QCOMPARE(parsedApplicationPath, QDir::cleanPath(applicationPath));
}

void WindowsInstallerTest::rejectsIncorrectArgumentCount()
{
    WindowsInstaller installer;

    unsigned long processId = 0;
    QString archivePath;
    QString applicationPath;

    QVERIFY(!installer.validateArguments(
        {"HeatControlUpdater.exe", "1234"},
        processId,
        archivePath,
        applicationPath
        ));
}

void WindowsInstallerTest::rejectsInvalidProcessId()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    const QString applicationPath =
        temporaryDirectory.filePath("HeatControl.exe");

    QVERIFY(createFile(archivePath));
    QVERIFY(createFile(applicationPath));

    WindowsInstaller installer;

    unsigned long processId = 0;
    QString parsedArchivePath;
    QString parsedApplicationPath;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "invalid",
            archivePath,
            applicationPath
        },
        processId,
        parsedArchivePath,
        parsedApplicationPath
        ));

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "0",
            archivePath,
            applicationPath
        },
        processId,
        parsedArchivePath,
        parsedApplicationPath
        ));

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "4294967296",
            archivePath,
            applicationPath
        },
        processId,
        parsedArchivePath,
        parsedApplicationPath
        ));
}

void WindowsInstallerTest::rejectsMissingArchive()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString applicationPath =
        temporaryDirectory.filePath("HeatControl.exe");

    QVERIFY(createFile(applicationPath));

    WindowsInstaller installer;

    unsigned long processId = 0;
    QString archivePath;
    QString parsedApplicationPath;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "1234",
            temporaryDirectory.filePath("missing.zip"),
            applicationPath
        },
        processId,
        archivePath,
        parsedApplicationPath
        ));
}

void WindowsInstallerTest::rejectsMissingApplication()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    QVERIFY(createFile(archivePath));

    WindowsInstaller installer;

    unsigned long processId = 0;
    QString parsedArchivePath;
    QString applicationPath;

    QVERIFY(!installer.validateArguments(
        {
            "HeatControlUpdater.exe",
            "1234",
            archivePath,
            temporaryDirectory.filePath("missing.exe")
        },
        processId,
        parsedArchivePath,
        applicationPath
        ));
}

void WindowsInstallerTest::acceptsSafeArchivePaths()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(installer.validateArchiveEntryPath(
        "bin/HeatControl.exe",
        false,
        relativePath
        ));

    QCOMPARE(relativePath, QString("bin/HeatControl.exe"));

    QVERIFY(installer.validateArchiveEntryPath(
        "plugins/",
        true,
        relativePath
        ));

    QCOMPARE(relativePath, QString("plugins"));
}

void WindowsInstallerTest::rejectsAbsoluteArchivePaths()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(!installer.validateArchiveEntryPath(
        "/Windows/system32/file.dll",
        false,
        relativePath
        ));

    QVERIFY(!installer.validateArchiveEntryPath(
        "\\Windows\\system32\\file.dll",
        false,
        relativePath
        ));
}

void WindowsInstallerTest::rejectsParentDirectoryTraversal()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(!installer.validateArchiveEntryPath(
        "../outside.txt",
        false,
        relativePath
        ));

    QVERIFY(!installer.validateArchiveEntryPath(
        "bin/../../outside.txt",
        false,
        relativePath
        ));
}

void WindowsInstallerTest::rejectsWindowsDrivePaths()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(!installer.validateArchiveEntryPath(
        "C:/Windows/file.dll",
        false,
        relativePath
        ));
}

void WindowsInstallerTest::rejectsReservedDeviceNames()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(!installer.validateArchiveEntryPath(
        "bin/CON.txt",
        false,
        relativePath
        ));

    QVERIFY(!installer.validateArchiveEntryPath(
        "bin/LPT1.log",
        false,
        relativePath
        ));
}

void WindowsInstallerTest::rejectsTrailingDotsAndSpaces()
{
    WindowsInstaller installer;

    QString relativePath;

    QVERIFY(!installer.validateArchiveEntryPath(
        "bin/file.",
        false,
        relativePath
        ));

    QVERIFY(!installer.validateArchiveEntryPath(
        "bin/file ",
        false,
        relativePath
        ));
}

void WindowsInstallerTest::acceptsValidArchivePathLists()
{
    WindowsInstaller installer;

    QVERIFY(installer.validateArchivePaths(
        {
            "bin",
            "bin/HeatControl.exe",
            "plugins",
            "plugins/platforms/qwindows.dll"
        },
        {
            true,
            false,
            true,
            false
        }
        ));
}

void WindowsInstallerTest::rejectsDuplicateArchivePaths()
{
    WindowsInstaller installer;

    QVERIFY(!installer.validateArchivePaths(
        {
            "bin/file.dll",
            "bin/file.dll"
        },
        {
            false,
            false
        }
        ));

    QVERIFY(!installer.validateArchivePaths(
        {
            "bin/file.dll",
            "BIN/FILE.DLL"
        },
        {
            false,
            false
        }
        ));
}

void WindowsInstallerTest::rejectsFileDirectoryConflicts()
{
    WindowsInstaller installer;

    QVERIFY(!installer.validateArchivePaths(
        {
            "bin",
            "bin/file.dll"
        },
        {
            false,
            false
        }
        ));
}

void WindowsInstallerTest::rejectsFilesWithChildren()
{
    WindowsInstaller installer;

    QVERIFY(!installer.validateArchivePaths(
        {
            "bin",
            "bin/platforms/qwindows.dll"
        },
        {
            false,
            false
        }
        ));
}

void WindowsInstallerTest::rejectsMismatchedPathLists()
{
    WindowsInstaller installer;

    QVERIFY(!installer.validateArchivePaths(
        {
            "bin/file.dll"
        },
        {}
        ));
}

void WindowsInstallerTest::acceptsWindowsArchiveEntryType()
{
    WindowsInstaller installer;

    mz_zip_archive_file_stat fileStat = {};
    fileStat.m_version_made_by = 0;

    QVERIFY(installer.validateArchiveEntryType(fileStat));
}

void WindowsInstallerTest::acceptsUnixRegularFile()
{
    WindowsInstaller installer;

    mz_zip_archive_file_stat fileStat = {};

    fileStat.m_version_made_by = 3 << 8;
    fileStat.m_external_attr = 0100644 << 16;
    fileStat.m_is_directory = false;

    QVERIFY(installer.validateArchiveEntryType(fileStat));
}

void WindowsInstallerTest::acceptsUnixDirectory()
{
    WindowsInstaller installer;

    mz_zip_archive_file_stat fileStat = {};

    fileStat.m_version_made_by = 3 << 8;
    fileStat.m_external_attr = 0040755 << 16;
    fileStat.m_is_directory = true;

    QVERIFY(installer.validateArchiveEntryType(fileStat));
}

void WindowsInstallerTest::rejectsUnixSymbolicLink()
{
    WindowsInstaller installer;

    mz_zip_archive_file_stat fileStat = {};

    fileStat.m_version_made_by = 3 << 8;
    fileStat.m_external_attr = 0120777 << 16;
    fileStat.m_is_directory = false;

    QVERIFY(!installer.validateArchiveEntryType(fileStat));
}

void WindowsInstallerTest::rejectsUnsupportedArchivePlatform()
{
    WindowsInstaller installer;

    mz_zip_archive_file_stat fileStat = {};

    fileStat.m_version_made_by = 10 << 8;

    QVERIFY(!installer.validateArchiveEntryType(fileStat));
}

void WindowsInstallerTest::extractsValidArchive()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    const QString destinationPath =
        temporaryDirectory.filePath("extracted");

    QVERIFY(createZipArchive(
        archivePath,
        {
            "HeatControl.exe",
            "qt.conf"
        },
        {
            "application",
            "configuration"
        }
        ));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(installer.extractArchive(
        archivePath,
        destinationPath,
        extractedFiles
        ));

    QCOMPARE(extractedFiles.size(), 2);

    QCOMPARE(
        readFile(destinationPath + "/HeatControl.exe"),
        QByteArray("application")
        );

    QCOMPARE(
        readFile(destinationPath + "/qt.conf"),
        QByteArray("configuration")
        );
}

void WindowsInstallerTest::extractsNestedDirectories()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("update.zip");

    const QString destinationPath =
        temporaryDirectory.filePath("extracted");

    QVERIFY(createZipArchive(
        archivePath,
        {
            "bin/HeatControl.exe",
            "plugins/platforms/qwindows.dll"
        },
        {
            "application",
            "plugin"
        }
        ));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(installer.extractArchive(
        archivePath,
        destinationPath,
        extractedFiles
        ));

    QCOMPARE(extractedFiles.size(), 2);

    QCOMPARE(
        readFile(destinationPath + "/bin/HeatControl.exe"),
        QByteArray("application")
        );

    QCOMPARE(
        readFile(destinationPath + "/plugins/platforms/qwindows.dll"),
        QByteArray("plugin")
        );
}

void WindowsInstallerTest::rejectsCorruptedArchive()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("corrupted.zip");

    QFile file(archivePath);

    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write("not a zip archive"), qint64(17));
    file.close();

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));
}

void WindowsInstallerTest::rejectsArchiveWithDuplicateEntries()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("duplicate.zip");

    QVERIFY(createZipArchive(
        archivePath,
        {
            "bin/file.dll",
            "bin/file.dll"
        },
        {
            "first",
            "second"
        }
        ));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));
}

void WindowsInstallerTest::rejectsArchiveWithParentDirectoryTraversal()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("unsafe.zip");

    QVERIFY(createZipArchive(
        archivePath,
        {
            "../outside.txt"
        },
        {
            "unsafe"
        }
        ));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));

    QVERIFY(!QFileInfo::exists(
        temporaryDirectory.filePath("outside.txt")
        ));
}

void WindowsInstallerTest::rejectsArchiveWithAbsolutePath()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("absolute.zip");

    // First create a valid archive.
    QVERIFY(createZipArchive(
        archivePath,
        {
            "x/out.txt"
        },
        {
            "unsafe"
        }
        ));

    // Modify the filename in both ZIP headers.
    // The resulting entry starts with "//", making it an absolute path.
    QFile file(archivePath);
    QVERIFY(file.open(QIODevice::ReadWrite));

    QByteArray archiveData = file.readAll();

    QCOMPARE(archiveData.count("x/out.txt"), 2);

    archiveData.replace("x/out.txt", "//out.txt");

    QVERIFY(file.resize(0));
    QVERIFY(file.seek(0));

    QCOMPARE(
        file.write(archiveData),
        static_cast<qint64>(archiveData.size())
        );

    QVERIFY(file.flush());
    file.close();

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));
}

void WindowsInstallerTest::rejectsArchiveWithTooManyEntries()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("large.zip");

    QStringList names;
    QList<QByteArray> contents;

    for (int i = 0; i < 10001; ++i) {
        names.append(QString("file%1.txt").arg(i));
        contents.append("x");
    }

    QVERIFY(createZipArchive(archivePath, names, contents));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));
}

void WindowsInstallerTest::rejectsArchiveWithOversizedFile()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString archivePath =
        temporaryDirectory.filePath("oversized.zip");

    QByteArray contents(256 * 1024 * 1024 + 1, 'x');

    QVERIFY(createZipArchive(
        archivePath,
        {
            "large.bin"
        },
        {
            contents
        }
        ));

    WindowsInstaller installer;
    QStringList extractedFiles;

    QVERIFY(!installer.extractArchive(
        archivePath,
        temporaryDirectory.filePath("extracted"),
        extractedFiles
        ));
}

void WindowsInstallerTest::rejectsRestartWhenApplicationDoesNotExist()
{
    WindowsInstaller installer;

    QVERIFY(!installer.restartApplication(
        "C:/nonexistent/HeatControl.exe"
        ));
}

void WindowsInstallerTest::restartsApplication()
{
    WindowsInstaller installer;

    const QString testExecutable =
        QCoreApplication::applicationFilePath();

    QVERIFY(installer.restartApplication(
        testExecutable,
        {"-functions"}
        ));
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    WindowsInstallerTest test;
    return QTest::qExec(&test, argc, argv);
}
