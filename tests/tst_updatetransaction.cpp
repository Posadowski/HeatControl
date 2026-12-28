#include "tst_updatetransaction.h"

#include "src/installer/common/UpdateTransaction.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

namespace
{

bool writeFile(const QString &path, const QByteArray &content)
{
    const QFileInfo info(path);

    if (!QDir().mkpath(info.absolutePath())) {
        return false;
    }

    QFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    return file.write(content) == content.size();
}

QByteArray readFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }

    return file.readAll();
}

bool createSymbolicLink(
    const QString &targetPath,
    const QString &linkPath
    )
{
    if (!QFile::link(targetPath, linkPath)) {
        return false;
    }

    return QFileInfo(linkPath).isSymLink();
}

} // namespace

void UpdateTransactionTest::installsFilesAndPreservesUnrelatedFiles()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        sourceDirectory + "/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/app.exe",
        "old application"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/settings.ini",
        "user settings"
        ));

    UpdateTransaction transaction;
    QStringList backedUpFiles;

    QVERIFY(transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"app.exe"},
        &backedUpFiles
        ));

    QCOMPARE(
        readFile(destinationDirectory + "/app.exe"),
        QByteArray("new application")
        );

    QCOMPARE(
        readFile(destinationDirectory + "/settings.ini"),
        QByteArray("user settings")
        );

    QCOMPARE(backedUpFiles, QStringList({"app.exe"}));
}

void UpdateTransactionTest::rollsBackPartialInstallation()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        sourceDirectory + "/first.txt",
        "new first"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/first.txt",
        "old first"
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"first.txt", "missing.txt"}
        ));

    QCOMPARE(
        readFile(destinationDirectory + "/first.txt"),
        QByteArray("old first")
        );
}

void UpdateTransactionTest::failsWhenBackupCannotBeCreated()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        sourceDirectory + "/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/app.exe",
        "old application"
        ));

    QVERIFY(writeFile(backupDirectory, "not a directory"));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"app.exe"}
        ));

    QCOMPARE(
        readFile(destinationDirectory + "/app.exe"),
        QByteArray("old application")
        );
}

void UpdateTransactionTest::succeedsWithEmptyFileList()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    UpdateTransaction transaction;

    QVERIFY(transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {}
        ));
}

void UpdateTransactionTest::rollsBackAfterSuccessfulInstallation()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        sourceDirectory + "/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/app.exe",
        "old application"
        ));

    UpdateTransaction transaction;
    QStringList backedUpFiles;

    QVERIFY(transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"app.exe"},
        &backedUpFiles
        ));

    QVERIFY(transaction.rollback(
        backupDirectory,
        destinationDirectory,
        backedUpFiles,
        {"app.exe"}
        ));

    QCOMPARE(
        readFile(destinationDirectory + "/app.exe"),
        QByteArray("old application")
        );
}

void UpdateTransactionTest::preservesFilePermissions()
{
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    const QString sourcePath =
        sourceDirectory + "/app";

    const QString destinationPath =
        destinationDirectory + "/app";

    QVERIFY(writeFile(sourcePath, "new application"));
    QVERIFY(writeFile(destinationPath, "old application"));

    QFileDevice::Permissions sourcePermissions =
        QFileDevice::ReadOwner
        | QFileDevice::WriteOwner;

    QFileDevice::Permissions destinationPermissions =
        QFileDevice::ReadOwner
        | QFileDevice::WriteOwner;

#ifdef Q_OS_LINUX
    sourcePermissions |= QFileDevice::ExeOwner;
#endif

    QVERIFY(QFile::setPermissions(sourcePath, sourcePermissions));
    QVERIFY(QFile::setPermissions(destinationPath, destinationPermissions));

    UpdateTransaction transaction;
    QStringList backedUpFiles;

    // Install the new file.
    QVERIFY(transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"app"},
        &backedUpFiles
        ));

    QCOMPARE(
        readFile(destinationPath),
        QByteArray("new application")
        );

    QFileDevice::Permissions installedPermissions =
        QFileInfo(destinationPath).permissions();

    QVERIFY(
        (installedPermissions & sourcePermissions) == sourcePermissions
        );

#ifdef Q_OS_LINUX
    QVERIFY(installedPermissions & QFileDevice::ExeOwner);
#endif

    // Restore the original file.
    QVERIFY(transaction.rollback(
        backupDirectory,
        destinationDirectory,
        backedUpFiles,
        {"app"}
        ));

    QCOMPARE(
        readFile(destinationPath),
        QByteArray("old application")
        );

    const QFileDevice::Permissions restoredPermissions =
        QFileInfo(destinationPath).permissions();

    QVERIFY(
        (restoredPermissions & destinationPermissions)
        == destinationPermissions
        );

#ifdef Q_OS_LINUX
    QVERIFY(!(restoredPermissions & QFileDevice::ExeOwner));
#endif
}

void UpdateTransactionTest::acceptsValidRelativePaths()
{
    QVERIFY(UpdateTransaction::isValidRelativePath("app.exe"));
    QVERIFY(UpdateTransaction::isValidRelativePath("bin/app.exe"));
    QVERIFY(UpdateTransaction::isValidRelativePath(
        "plugins/platforms/plugin.dll"
        ));
}

void UpdateTransactionTest::rejectsUnsafeRelativePaths()
{
    QVERIFY(!UpdateTransaction::isValidRelativePath("../app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("/app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("\\app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("C:/app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("C:app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("bin\\app.exe"));
}

void UpdateTransactionTest::rejectsPathsWithEmptyComponents()
{
    QVERIFY(!UpdateTransaction::isValidRelativePath(""));
    QVERIFY(!UpdateTransaction::isValidRelativePath("bin//app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("bin/"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("/bin"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("bin/./app.exe"));
    QVERIFY(!UpdateTransaction::isValidRelativePath("bin/../app.exe"));
}

// -----------------------------------------------------------------------------
// Symbolic link tests
// -----------------------------------------------------------------------------

void UpdateTransactionTest::rejectsSymbolicLinkInSourceDirectory()
{
#ifndef Q_OS_LINUX
    QSKIP("Symbolic link tests run only on Linux.");
#else
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    const QString externalDirectory =
        temporaryDirectory.filePath("external");

    QVERIFY(writeFile(
        externalDirectory + "/app.exe",
        "external application"
        ));

    QVERIFY(QDir().mkpath(sourceDirectory));
    QVERIFY(QDir().mkpath(destinationDirectory));

    QVERIFY(createSymbolicLink(
        externalDirectory,
        sourceDirectory + "/external"
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"external/app.exe"}
        ));

    QVERIFY(!QFileInfo::exists(
        destinationDirectory + "/external/app.exe"
        ));

    QCOMPARE(
        readFile(externalDirectory + "/app.exe"),
        QByteArray("external application")
        );
#endif
}

void UpdateTransactionTest::rejectsSymbolicLinkInDestinationDirectory()
{
#ifndef Q_OS_LINUX
    QSKIP("Symbolic link tests run only on Linux.");
#else
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    const QString externalDirectory =
        temporaryDirectory.filePath("external");

    QVERIFY(writeFile(
        sourceDirectory + "/external/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        externalDirectory + "/app.exe",
        "external application"
        ));

    QVERIFY(QDir().mkpath(destinationDirectory));

    QVERIFY(createSymbolicLink(
        externalDirectory,
        destinationDirectory + "/external"
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"external/app.exe"}
        ));

    QCOMPARE(
        readFile(externalDirectory + "/app.exe"),
        QByteArray("external application")
        );
#endif
}

void UpdateTransactionTest::rejectsSymbolicLinkInBackupDirectory()
{
#ifndef Q_OS_LINUX
    QSKIP("Symbolic link tests run only on Linux.");
#else
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    const QString externalDirectory =
        temporaryDirectory.filePath("external");

    QVERIFY(writeFile(
        sourceDirectory + "/external/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        destinationDirectory + "/external/app.exe",
        "old application"
        ));

    QVERIFY(writeFile(
        externalDirectory + "/app.exe",
        "external backup"
        ));

    QVERIFY(QDir().mkpath(backupDirectory));

    QVERIFY(createSymbolicLink(
        externalDirectory,
        backupDirectory + "/external"
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationDirectory,
        backupDirectory,
        {"external/app.exe"}
        ));

    QCOMPARE(
        readFile(destinationDirectory + "/external/app.exe"),
        QByteArray("old application")
        );

    QCOMPARE(
        readFile(externalDirectory + "/app.exe"),
        QByteArray("external backup")
        );
#endif
}

void UpdateTransactionTest::rejectsSymbolicLinkAsSourceRoot()
{
#ifndef Q_OS_LINUX
    QSKIP("Symbolic link tests run only on Linux.");
#else
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString realSourceDirectory =
        temporaryDirectory.filePath("real-source");

    const QString sourceLink =
        temporaryDirectory.filePath("source-link");

    const QString destinationDirectory =
        temporaryDirectory.filePath("destination");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        realSourceDirectory + "/app.exe",
        "new application"
        ));

    QVERIFY(QDir().mkpath(destinationDirectory));

    QVERIFY(createSymbolicLink(
        realSourceDirectory,
        sourceLink
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceLink,
        destinationDirectory,
        backupDirectory,
        {"app.exe"}
        ));

    QVERIFY(!QFileInfo::exists(
        destinationDirectory + "/app.exe"
        ));
#endif
}

void UpdateTransactionTest::rejectsSymbolicLinkAsDestinationRoot()
{
#ifndef Q_OS_LINUX
    QSKIP("Symbolic link tests run only on Linux.");
#else
    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString sourceDirectory =
        temporaryDirectory.filePath("source");

    const QString realDestinationDirectory =
        temporaryDirectory.filePath("real-destination");

    const QString destinationLink =
        temporaryDirectory.filePath("destination-link");

    const QString backupDirectory =
        temporaryDirectory.filePath("backup");

    QVERIFY(writeFile(
        sourceDirectory + "/app.exe",
        "new application"
        ));

    QVERIFY(writeFile(
        realDestinationDirectory + "/app.exe",
        "old application"
        ));

    QVERIFY(createSymbolicLink(
        realDestinationDirectory,
        destinationLink
        ));

    UpdateTransaction transaction;

    QVERIFY(!transaction.apply(
        sourceDirectory,
        destinationLink,
        backupDirectory,
        {"app.exe"}
        ));

    QCOMPARE(
        readFile(realDestinationDirectory + "/app.exe"),
        QByteArray("old application")
        );
#endif
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    UpdateTransactionTest test;
    return QTest::qExec(&test, argc, argv);
}
