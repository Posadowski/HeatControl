#include "WindowsInstaller.h"
#include "../common/UpdateTransaction.h"

#include <QFileInfo>
#include <QDir>
#include <QDebug>
#include <QStringList>
#include <QTemporaryDir>
#include <QFile>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QProcess>

#include <miniz.h>

#include <windows.h>

namespace
{
constexpr quint64 MaxArchiveEntries = 10000;
constexpr quint64 MaxFileSize = 256ULL * 1024 * 1024;
constexpr quint64 MaxTotalSize = 1024ULL * 1024 * 1024;
}

bool WindowsInstaller::validateArguments(
    const QStringList &arguments,
    unsigned long &processId,
    QString &archivePath,
    QString &applicationPath
    ) const
{
    if (arguments.size() != 4) {
        qCritical() << "Invalid arguments.";
        return false;
    }

    bool pidValid = false;
    const qulonglong parsedPid = arguments.at(1).toULongLong(&pidValid);

    if (!pidValid || parsedPid == 0 || parsedPid > MAXDWORD) {
        qCritical() << "Invalid process ID.";
        return false;
    }

    processId = static_cast<unsigned long>(parsedPid);

    archivePath = QDir::cleanPath(arguments.at(2));
    applicationPath = QDir::cleanPath(arguments.at(3));

    if (!QFileInfo(archivePath).isFile()) {
        qCritical() << "Update archive does not exist:" << archivePath;
        return false;
    }

    if (!QFileInfo(applicationPath).isFile()) {
        qCritical() << "Application executable does not exist:" << applicationPath;
        return false;
    }

    return true;
}

void *WindowsInstaller::openProcess(unsigned long processId) const
{
    return OpenProcess(
        SYNCHRONIZE,
        FALSE,
        static_cast<DWORD>(processId)
        );
}

bool WindowsInstaller::waitForProcess(unsigned long processId)
{
    HANDLE process = static_cast<HANDLE>(openProcess(processId));

    if (!process) {
        const DWORD error = GetLastError();

        if (error == ERROR_INVALID_PARAMETER) {
            return true;
        }

        qCritical() << "Unable to open application process. Error:" << error;
        return false;
    }

    const DWORD result = WaitForSingleObject(process, INFINITE);

    CloseHandle(process);

    if (result != WAIT_OBJECT_0) {
        qCritical() << "Waiting for application process failed.";
        return false;
    }

    return true;
}

bool WindowsInstaller::validateArchiveEntryPath(
    const QString &entryPath,
    bool isDirectory,
    QString &relativePath
    ) const
{
    if (entryPath.isEmpty()) {
        return false;
    }

    QString normalizedPath = entryPath;
    normalizedPath.replace('\\', '/');

    // Reject absolute paths and Windows drive paths.
    if (normalizedPath.startsWith('/')) {
        return false;
    }

    if (normalizedPath.contains(':')) {
        return false;
    }

    if (normalizedPath.contains(QChar::Null)) {
        return false;
    }

    if (isDirectory && normalizedPath.endsWith('/')) {
        normalizedPath.chop(1);
    }

    if (normalizedPath.isEmpty()) {
        return false;
    }

    const QStringList components = normalizedPath.split('/');

    for (const QString &component : components) {
        if (component.isEmpty()
            || component == "."
            || component == ".."
            || component.endsWith('.')
            || component.endsWith(' ')) {
            return false;
        }

        // Reject Windows reserved device names.
        const QString baseName =
            component.section('.', 0, 0).toUpper();

        static const QSet<QString> reservedNames = {
            "CON", "PRN", "AUX", "NUL",
            "COM1", "COM2", "COM3", "COM4", "COM5",
            "COM6", "COM7", "COM8", "COM9",
            "LPT1", "LPT2", "LPT3", "LPT4", "LPT5",
            "LPT6", "LPT7", "LPT8", "LPT9"
        };

        if (reservedNames.contains(baseName)) {
            return false;
        }
    }

    relativePath = components.join('/');

    return true;
}

bool WindowsInstaller::validateArchiveEntryType(
    const mz_zip_archive_file_stat &fileStat
    ) const
{
    constexpr mz_uint16 UnixPlatform = 3;

    const mz_uint16 platform =
        fileStat.m_version_made_by >> 8;

    // Windows/DOS archives do not provide POSIX file types.
    if (platform == 0) {
        return true;
    }

    // Reject archives created by unsupported platforms.
    if (platform != UnixPlatform) {
        return false;
    }

    constexpr mz_uint32 UnixFileTypeMask = 0170000;
    constexpr mz_uint32 UnixRegularFile = 0100000;
    constexpr mz_uint32 UnixDirectory = 0040000;

    const mz_uint32 unixAttributes =
        fileStat.m_external_attr >> 16;

    const mz_uint32 fileType =
        unixAttributes & UnixFileTypeMask;

    if (fileStat.m_is_directory) {
        return fileType == 0 || fileType == UnixDirectory;
    }

    return fileType == 0 || fileType == UnixRegularFile;
}

bool WindowsInstaller::extractArchive(
    const QString &archivePath,
    const QString &destinationPath,
    QStringList &extractedFiles
    ) const
{
    extractedFiles.clear();
    mz_zip_archive archive = {};

    const QByteArray archiveFileName =
        QFile::encodeName(archivePath);

    if (!mz_zip_reader_init_file(
            &archive,
            archiveFileName.constData(),
            0)) {
        qCritical() << "Unable to open update archive.";
        return false;
    }

    bool success = true;
    quint64 totalUncompressedSize = 0;

    const mz_uint fileCount =
        mz_zip_reader_get_num_files(&archive);

    if (fileCount == 0 || fileCount > MaxArchiveEntries) {
        qCritical() << "Invalid number of archive entries:" << fileCount;
        mz_zip_reader_end(&archive);
        return false;
    }

    QStringList archivePaths;
    QList<bool> archiveDirectories;

    archivePaths.reserve(static_cast<qsizetype>(fileCount));
    archiveDirectories.reserve(static_cast<qsizetype>(fileCount));

    // Phase 1: validate every archive entry before extracting anything.
    for (mz_uint i = 0; i < fileCount; ++i) {
        mz_zip_archive_file_stat fileStat = {};

        if (!mz_zip_reader_file_stat(&archive, i, &fileStat)) {
            qCritical() << "Unable to read archive entry:" << i;
            success = false;
            break;
        }

        if (fileStat.m_is_encrypted || !fileStat.m_is_supported) {
            qCritical() << "Encrypted or unsupported archive entry:" << i;
            success = false;
            break;
        }

        if (!validateArchiveEntryType(fileStat)) {
            qCritical() << "Unsupported archive entry type:"
                        << i
                        << fileStat.m_filename;
            success = false;
            break;
        }

        const mz_uint filenameSize =
            mz_zip_reader_get_filename(&archive, i, nullptr, 0);

        if (filenameSize < 2 || filenameSize > 65536) {
            qCritical() << "Invalid archive entry filename.";
            success = false;
            break;
        }

        QByteArray filenameBuffer(
            static_cast<qsizetype>(filenameSize),
            '\0'
            );

        if (mz_zip_reader_get_filename(
                &archive,
                i,
                filenameBuffer.data(),
                filenameSize) != filenameSize) {
            qCritical() << "Unable to read complete archive entry filename.";
            success = false;
            break;
        }

        const QString entryName = QString::fromUtf8(
            filenameBuffer.constData(),
            static_cast<qsizetype>(filenameSize - 1)
            );

        QString relativePath;

        if (!validateArchiveEntryPath(
                entryName,
                fileStat.m_is_directory != 0,
                relativePath)) {
            qCritical() << "Unsafe archive entry path:" << entryName;
            success = false;
            break;
        }

        if (!fileStat.m_is_directory) {
            if (fileStat.m_uncomp_size > MaxFileSize
                || fileStat.m_uncomp_size >
                       MaxTotalSize - totalUncompressedSize) {
                qCritical() << "Archive exceeds allowed size:"
                            << relativePath;
                success = false;
                break;
            }

            totalUncompressedSize += fileStat.m_uncomp_size;
        }

        archivePaths.append(relativePath);
        archiveDirectories.append(fileStat.m_is_directory != 0);

        if (!fileStat.m_is_directory) {
            extractedFiles.append(relativePath);
        }
    }

    if (success && !validateArchivePaths(
            archivePaths,
            archiveDirectories)) {
        success = false;
    }

    // Phase 2: extract only after successful validation.
    for (mz_uint i = 0; success && i < fileCount; ++i) {
        const QString relativePath =
            archivePaths.at(static_cast<qsizetype>(i));

        const QString outputPath =
            QDir(destinationPath).filePath(relativePath);

        if (archiveDirectories.at(static_cast<qsizetype>(i))) {
            if (!QDir().mkpath(outputPath)) {
                qCritical() << "Unable to create directory:" << outputPath;
                success = false;
            }

            continue;
        }

        const QString parentPath =
            QFileInfo(outputPath).absolutePath();

        if (!QDir().mkpath(parentPath)) {
            qCritical() << "Unable to create directory:" << parentPath;
            success = false;
            break;
        }

        size_t extractedSize = 0;

        void *fileData = mz_zip_reader_extract_to_heap(
            &archive,
            i,
            &extractedSize,
            0
            );

        mz_zip_archive_file_stat fileStat = {};

        if (!mz_zip_reader_file_stat(&archive, i, &fileStat)
            || extractedSize != fileStat.m_uncomp_size
            || (!fileData && extractedSize != 0)) {
            qCritical() << "Unable to extract archive entry:"
                        << relativePath;

            mz_free(fileData);
            success = false;
            break;
        }

        QFile outputFile(outputPath);

        if (!outputFile.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
            qCritical() << "Unable to create extracted file:"
                        << outputPath;

            mz_free(fileData);
            success = false;
            break;
        }

        const qint64 bytesWritten = outputFile.write(
            static_cast<const char *>(fileData),
            static_cast<qint64>(extractedSize)
            );

        outputFile.close();
        mz_free(fileData);

        if (bytesWritten != static_cast<qint64>(extractedSize)) {
            qCritical() << "Unable to write extracted file:"
                        << outputPath;
            success = false;
            break;
        }
    }

    mz_zip_reader_end(&archive);

    if (!success) {
        qCritical() << "Archive extraction failed.";
        return false;
    }

    qInfo() << "Archive extracted successfully.";
    qInfo() << "Extracted entries:" << fileCount;
    qInfo() << "Uncompressed size:" << totalUncompressedSize;

    return true;
}


int WindowsInstaller::run(int argc, char *argv[])
{
    QStringList arguments;

    for (int i = 0; i < argc; ++i) {
        arguments.append(QString::fromLocal8Bit(argv[i]));
    }

    unsigned long processId = 0;
    QString archivePath;
    QString applicationPath;

    if (!validateArguments(
            arguments,
            processId,
            archivePath,
            applicationPath)) {
        return 1;
    }

    qInfo() << "Waiting for HeatControl to close...";

    if (!waitForProcess(processId)) {
        return 2;
    }

    qInfo() << "HeatControl has closed.";

    QFileInfo applicationInfo(applicationPath);
    QDir installationDirectory(applicationInfo.absolutePath());

    if (!installationDirectory.cdUp()) {
        qCritical() << "Unable to determine installation directory.";
        return 3;
    }

    const QString installationPath =
        installationDirectory.absolutePath();

    qInfo() << "Installation directory:" << installationPath;

    QTemporaryDir temporaryDirectory(
        QDir::tempPath() + "/HeatControlUpdate-XXXXXX"
        );

    if (!temporaryDirectory.isValid()) {
        qCritical() << "Unable to create temporary directory.";
        return 3;
    }

    const QString extractedPath =
        temporaryDirectory.filePath("extracted");

    const QString backupPath =
        temporaryDirectory.filePath("backup");

    if (!QDir().mkpath(extractedPath)) {
        qCritical() << "Unable to create extraction directory.";
        return 4;
    }

    qInfo() << "Extracting update archive...";

    QStringList extractedFiles;

    if (!extractArchive(
            archivePath,
            extractedPath,
            extractedFiles)) {
        return 4;
    }

    qInfo() << "Files available for installation:"
            << extractedFiles.size();


    UpdateTransaction transaction;
    QStringList backedUpFiles;

    if (!transaction.apply(
            extractedPath,
            installationPath,
            backupPath,
            extractedFiles,
            &backedUpFiles)) {
        qCritical() << "Update installation failed.";
        return 6;
    }

    qInfo() << "Update installed successfully.";

    if (!restartApplication(applicationPath)) {
        qCritical() << "Unable to restart updated application.";
        qWarning() << "Attempting to restore previous version.";

        if (!transaction.rollback(
                backupPath,
                installationPath,
                backedUpFiles,
                extractedFiles)) {
            qCritical() << "Application rollback failed.";
            return 8;
        }

        return 7;
    }

    return 0;
}

bool WindowsInstaller::validateArchivePaths(
    const QStringList &paths,
    const QList<bool> &directories
    ) const
{
    if (paths.size() != directories.size()) {
        return false;
    }

    QHash<QString, bool> pathTypes;

    for (qsizetype i = 0; i < paths.size(); ++i) {
        const QString path = paths.at(i).toCaseFolded();
        const bool isDirectory = directories.at(i);

        if (pathTypes.contains(path)) {
            qCritical() << "Duplicate archive entry:" << paths.at(i);
            return false;
        }

        pathTypes.insert(path, isDirectory);
    }

    for (qsizetype i = 0; i < paths.size(); ++i) {
        const QString path = paths.at(i).toCaseFolded();
        const bool isDirectory = directories.at(i);

        const QStringList components = path.split('/');

        // Every parent component must be a directory.
        QString parentPath;

        for (qsizetype j = 0; j < components.size() - 1; ++j) {
            if (!parentPath.isEmpty()) {
                parentPath += '/';
            }

            parentPath += components.at(j);

            const auto parent = pathTypes.constFind(parentPath);

            if (parent != pathTypes.cend() && !parent.value()) {
                qCritical() << "Archive file conflicts with directory:"
                            << parentPath;
                return false;
            }
        }

        // A file cannot contain other entries.
        if (!isDirectory) {
            const QString prefix = path + '/';

            for (auto it = pathTypes.cbegin();
                 it != pathTypes.cend();
                 ++it) {
                if (it.key().startsWith(prefix)) {
                    qCritical() << "Archive file conflicts with child entry:"
                                << path;
                    return false;
                }
            }
        }
    }

    return true;
}

bool WindowsInstaller::restartApplication(
    const QString &applicationPath,
    const QStringList &arguments
    ) const
{
    const QFileInfo applicationInfo(applicationPath);

    if (!applicationInfo.exists() || !applicationInfo.isFile()) {
        qCritical() << "Updated application executable does not exist:"
                    << applicationPath;
        return false;
    }

    const QString absolutePath = applicationInfo.absoluteFilePath();
    const QString workingDirectory = applicationInfo.absolutePath();

    const bool started = QProcess::startDetached(
        absolutePath,
        arguments,
        workingDirectory
        );

    if (!started) {
        qCritical() << "Unable to restart application:"
                    << absolutePath;
        return false;
    }

    qInfo() << "Application restarted successfully:"
            << absolutePath;

    return true;
}
