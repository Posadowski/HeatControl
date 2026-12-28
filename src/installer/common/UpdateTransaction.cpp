#include "UpdateTransaction.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QDebug>
#include <QRegularExpression>
#include <QStringList>

namespace
{
constexpr qint64 CopyBufferSize = 1024 * 1024;
}

bool UpdateTransaction::isValidRelativePath(
    const QString &relativePath
    )
{
    if (relativePath.isEmpty()) {
        return false;
    }

    // Reject absolute paths and Windows drive paths.
    if (relativePath.startsWith('/')
        || relativePath.startsWith('\\')
        || QRegularExpression(R"(^[A-Za-z]:)").match(relativePath).hasMatch()) {
        return false;
    }

    // Use forward slashes as the portable path separator.
    if (relativePath.contains('\\')) {
        return false;
    }

    const QStringList components = relativePath.split(
        '/',
        Qt::KeepEmptyParts
        );

    for (const QString &component : components) {
        if (component.isEmpty()
            || component == "."
            || component == "..") {
            return false;
        }
    }

    return true;
}

bool UpdateTransaction::containsSymbolicLink(
    const QString &rootDirectory,
    const QString &relativePath
    ) const
{
    if (!isValidRelativePath(relativePath)) {
        return true;
    }

    // Resolve the root directory to an absolute, cleaned path.
    const QString absoluteRootPath = QDir::cleanPath(
        QFileInfo(rootDirectory).absoluteFilePath()
        );

    // Check the root directory and all its parent directories.
    QString currentPath = absoluteRootPath;

    while (!currentPath.isEmpty()) {
        const QFileInfo info(currentPath);

        if (info.isSymLink()) {
            qWarning() << "Symbolic link detected:" << currentPath;
            return true;
        }

        const QString parentPath = QFileInfo(currentPath)
                                       .dir()
                                       .absolutePath();

        if (parentPath == currentPath) {
            break;
        }

        currentPath = parentPath;
    }

    const QFileInfo rootInfo(absoluteRootPath);

    // A missing root directory is allowed at this stage.
    if (!rootInfo.exists()) {
        return false;
    }

    if (!rootInfo.isDir()) {
        qWarning() << "Root path is not a directory:" << absoluteRootPath;
        return true;
    }

    // Check every component of the relative path.
    const QStringList components = relativePath.split('/');

    currentPath = absoluteRootPath;

    for (int i = 0; i < components.size(); ++i) {
        currentPath = QDir(currentPath).filePath(components.at(i));

        const QFileInfo info(currentPath);

        if (info.isSymLink()) {
            qWarning() << "Symbolic link detected:" << currentPath;
            return true;
        }

        if (!info.exists()) {
            continue;
        }

        const bool isLastComponent = (i == components.size() - 1);

        if (!isLastComponent && !info.isDir()) {
            qWarning() << "Path component is not a directory:"
                       << currentPath;
            return true;
        }

        if (isLastComponent && !info.isFile() && !info.isDir()) {
            qWarning() << "Unsupported filesystem entry:" << currentPath;
            return true;
        }
    }

    return false;
}

bool UpdateTransaction::copyFile(
    const QString &sourcePath,
    const QString &destinationPath
    ) const
{
    QFile sourceFile(sourcePath);

    if (!sourceFile.open(QIODevice::ReadOnly)) {
        qWarning() << "Cannot open source file:" << sourcePath;
        return false;
    }

    // Preserve source file permissions.
    const QFileDevice::Permissions permissions = sourceFile.permissions();

    const QFileInfo destinationInfo(destinationPath);

    if (!QDir().mkpath(destinationInfo.absolutePath())) {
        qWarning() << "Cannot create destination directory:"
                   << destinationInfo.absolutePath();
        return false;
    }

    QSaveFile destinationFile(destinationPath);

    if (!destinationFile.open(QIODevice::WriteOnly)) {
        qWarning() << "Cannot open destination file:" << destinationPath;
        return false;
    }

    while (!sourceFile.atEnd()) {
        const QByteArray buffer = sourceFile.read(CopyBufferSize);

        if (buffer.isEmpty() && sourceFile.error() != QFileDevice::NoError) {
            qWarning() << "Cannot read source file:" << sourcePath;
            return false;
        }

        if (destinationFile.write(buffer) != buffer.size()) {
            qWarning() << "Cannot write destination file:" << destinationPath;
            return false;
        }
    }

    if (!destinationFile.commit()) {
        qWarning() << "Cannot commit destination file:" << destinationPath;
        return false;
    }

    if (!QFile::setPermissions(destinationPath, permissions)) {
        qWarning() << "Cannot preserve file permissions:" << destinationPath;
        return false;
    }

    return true;
}

bool UpdateTransaction::createBackup(
    const QString &sourceDirectory,
    const QString &backupDirectory,
    const QStringList &relativePaths,
    QStringList &backedUpFiles
    ) const
{
    backedUpFiles.clear();

    QDir sourceRoot(sourceDirectory);
    QDir backupRoot(backupDirectory);

    if (!backupRoot.mkpath(".")) {
        qWarning() << "Cannot create backup directory:" << backupDirectory;
        return false;
    }

    for (const QString &relativePath : relativePaths) {
        if (!isValidRelativePath(relativePath)) {
            qWarning() << "Unsafe backup path:" << relativePath;
            return false;
        }
        if (containsSymbolicLink(sourceDirectory, relativePath)
            || containsSymbolicLink(backupDirectory, relativePath)) {
            qWarning() << "Backup path contains a symbolic link:" << relativePath;
            return false;
        }
        const QString sourcePath = sourceRoot.filePath(relativePath);
        const QFileInfo sourceInfo(sourcePath);

        if (!sourceInfo.exists()) {
            continue;
        }

        if (!sourceInfo.isFile()) {
            qWarning() << "Backup source is not a regular file:" << sourcePath;
            return false;
        }

        const QString backupPath = backupRoot.filePath(relativePath);

        if (!copyFile(sourcePath, backupPath)) {
            return false;
        }

        backedUpFiles.append(relativePath);
    }

    return true;
}

bool UpdateTransaction::installFiles(
    const QString &sourceDirectory,
    const QString &destinationDirectory,
    const QStringList &relativePaths
    ) const
{
    QDir sourceRoot(sourceDirectory);
    QDir destinationRoot(destinationDirectory);

    for (const QString &relativePath : relativePaths) {
        if (!isValidRelativePath(relativePath)) {
            qWarning() << "Unsafe installation path:" << relativePath;
            return false;
        }
        if (containsSymbolicLink(sourceDirectory, relativePath)
            || containsSymbolicLink(destinationDirectory, relativePath)) {
            qWarning() << "Installation path contains a symbolic link:"
                       << relativePath;
            return false;
        }
        const QString sourcePath = sourceRoot.filePath(relativePath);
        const QString destinationPath = destinationRoot.filePath(relativePath);

        if (!QFileInfo::exists(sourcePath)) {
            qWarning() << "Update source file does not exist:" << sourcePath;
            return false;
        }

        if (!copyFile(sourcePath, destinationPath)) {
            return false;
        }
    }

    return true;
}

bool UpdateTransaction::restoreBackup(
    const QString &backupDirectory,
    const QString &destinationDirectory,
    const QStringList &backedUpFiles,
    const QStringList &installedFiles
    ) const
{
    QDir backupRoot(backupDirectory);
    QDir destinationRoot(destinationDirectory);

    bool success = true;

    for (const QString &relativePath : backedUpFiles) {
        if (!isValidRelativePath(relativePath)) {
            qWarning() << "Unsafe rollback path:" << relativePath;
            success = false;
            continue;
        }
        if (containsSymbolicLink(backupDirectory, relativePath)
            || containsSymbolicLink(destinationDirectory, relativePath)) {
            qWarning() << "Rollback path contains a symbolic link:"
                       << relativePath;
            success = false;
            continue;
        }
        const QString backupPath = backupRoot.filePath(relativePath);
        const QString destinationPath = destinationRoot.filePath(relativePath);

        if (!copyFile(backupPath, destinationPath)) {
            success = false;
        }
    }

    for (const QString &relativePath : installedFiles) {
        if (backedUpFiles.contains(relativePath)) {
            continue;
        }
        if (!isValidRelativePath(relativePath)
            || containsSymbolicLink(destinationDirectory, relativePath)) {
            qWarning() << "Unsafe rollback removal path:" << relativePath;
            success = false;
            continue;
        }
        const QString destinationPath = destinationRoot.filePath(relativePath);

        if (QFileInfo::exists(destinationPath)
            && !QFile::remove(destinationPath)) {
            qWarning() << "Cannot remove newly installed file:"
                       << destinationPath;
            success = false;
        }
    }

    return success;
}


bool UpdateTransaction::rollback(
    const QString &backupDirectory,
    const QString &destinationDirectory,
    const QStringList &backedUpFiles,
    const QStringList &installedFiles
    ) const
{
    qWarning() << "Restoring previous application files...";

    if (!restoreBackup(
            backupDirectory,
            destinationDirectory,
            backedUpFiles,
            installedFiles)) {
        qCritical() << "Rollback failed.";
        return false;
    }

    qInfo() << "Previous files successfully restored.";
    return true;
}

bool UpdateTransaction::apply(
    const QString &sourceDirectory,
    const QString &destinationDirectory,
    const QString &backupDirectory,
    const QStringList &relativePaths,
    QStringList *backedUpFiles
    ) const
{
    QStringList backupFiles;

    if (backedUpFiles) {
        backedUpFiles->clear();
    }

    qInfo() << "Creating update backup...";

    if (!createBackup(
            destinationDirectory,
            backupDirectory,
            relativePaths,
            backupFiles)) {
        qWarning() << "Cannot create update backup.";
        return false;
    }

    qInfo() << "Backup created. Files:" << backupFiles.size();
    qInfo() << "Installing update files...";

    if (installFiles(
            sourceDirectory,
            destinationDirectory,
            relativePaths)) {
        if (backedUpFiles) {
            *backedUpFiles = backupFiles;
        }

        qInfo() << "All update files installed successfully.";
        return true;
    }

    qWarning() << "Installation failed. Restoring backup...";

    if (!rollback(
            backupDirectory,
            destinationDirectory,
            backupFiles,
            relativePaths)) {
        qCritical() << "Rollback failed.";
        return false;
    }

    return false;
}
