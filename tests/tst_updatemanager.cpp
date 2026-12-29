#include "tst_updatemanager.h"
#include "src/update/UpdateManager.h"

#include <QtTest/QTest>
#include <QtTest/QSignalSpy>

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QHostAddress>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>

namespace {

class TestUpdateManager : public UpdateManager
{
public:
    using UpdateManager::UpdateManager;

    QString actualUpdaterPath() const
    {
        return UpdateManager::updaterPath();
    }

    QString actualInstalledApplicationPath() const
    {
        return UpdateManager::installedApplicationPath();
    }

    QString testUpdaterPath;
    QString testInstalledApplicationPath;

    QString startedProgram;
    QStringList startedArguments;

    bool installerStartResult = true;
    bool installerStarted = false;
    bool applicationQuit = false;
#ifdef Q_OS_ANDROID
    QUrl androidInstallerUrl;
    bool androidInstallerOpenResult = true;
    bool androidInstallerOpened = false;
#endif

protected:
    QString updaterPath() const override
    {
        return testUpdaterPath;
    }

    QString installedApplicationPath() const override
    {
        return testInstalledApplicationPath;
    }

    bool startInstaller(
        const QString &program,
        const QStringList &arguments
        ) override
    {
        installerStarted = true;
        startedProgram = program;
        startedArguments = arguments;

        return installerStartResult;
    }

    void quitApplication() override
    {
        applicationQuit = true;
    }
#ifdef Q_OS_ANDROID
    bool openAndroidPackageInstaller(const QUrl &url) override
    {
        androidInstallerOpened = true;
        androidInstallerUrl = url;

        return androidInstallerOpenResult;
    }
#endif
};

bool createExecutableFile(const QString &path)
{
    QFile file(path);

    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }

    if (file.write("test") != 4) {
        return false;
    }

    file.close();

    return QFile::setPermissions(
        path,
        QFileDevice::ReadOwner
            | QFileDevice::WriteOwner
            | QFileDevice::ExeOwner
        );
}

QByteArray createReleaseResponse(
    const QString &tagName,
    const QString &notes = QStringLiteral("Release notes"),
    const QString &url = QStringLiteral(
        "https://github.com/Posadowski/HeatControl/releases/tag/v0.2.0"
        ),
    const QJsonArray &assets = {}
    )
{
    QJsonObject release;
    release.insert("tag_name", tagName);
    release.insert("body", notes);
    release.insert("html_url", url);
    release.insert("assets", assets);

    return QJsonDocument(release).toJson(QJsonDocument::Compact);
}

QJsonObject createAsset(
    const QString &name,
    const QString &downloadUrl,
    qint64 size,
    const QString &digest
    )
{
    QJsonObject asset;
    asset.insert("name", name);
    asset.insert("browser_download_url", downloadUrl);
    asset.insert("size", size);
    asset.insert("digest", digest);

    return asset;
}

bool sendResponse(
    QTcpServer &server,
    int statusCode,
    const QByteArray &body
    )
{
    QElapsedTimer timer;
    timer.start();

    while (!server.hasPendingConnections() && timer.elapsed() < 3000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(10);
    }

    if (!server.hasPendingConnections()) {
        return false;
    }

    QTcpSocket *socket = server.nextPendingConnection();

    if (!socket) {
        return false;
    }

    const QByteArray statusText =
        statusCode == 200 ? "OK" : "Internal Server Error";

    QByteArray response;
    response += "HTTP/1.1 ";
    response += QByteArray::number(statusCode);
    response += " ";
    response += statusText;
    response += "\r\n";
    response += "Content-Type: application/octet-stream\r\n";
    response += "Content-Length: ";
    response += QByteArray::number(body.size());
    response += "\r\n";
    response += "Connection: close\r\n";
    response += "\r\n";
    response += body;

    if (socket->write(response) != response.size()) {
        return false;
    }

    while (socket->bytesToWrite() > 0) {
        if (!socket->waitForBytesWritten(1000)) {
            return false;
        }
    }

    socket->disconnectFromHost();

    return true;
}

QUrl serverUrl(const QTcpServer &server)
{
    return QUrl(
        QStringLiteral("http://127.0.0.1:%1/releases/latest")
            .arg(server.serverPort())
        );
}

QUrl downloadUrl(const QTcpServer &server)
{
    return QUrl(
        QStringLiteral("http://127.0.0.1:%1/update.zip")
            .arg(server.serverPort())
        );
}

bool prepareDownload(
    UpdateManager &manager,
    QTcpServer &releaseServer,
    QTcpServer &fileServer,
    const QString &fileName,
    const QByteArray &fileContents,
    const QString &digest,
    qint64 declaredSize
    )
{
    QJsonArray assets;

    assets.append(createAsset(
        fileName,
        downloadUrl(fileServer).toString(),
        declaredSize,
        digest
        ));

    manager.checkForUpdates();

    if (!sendResponse(
            releaseServer,
            200,
            createReleaseResponse(
                QStringLiteral("v0.2.0"),
                QStringLiteral("Release notes"),
                QStringLiteral("https://example.com/release"),
                assets
                )
            )) {
        return false;
    }

    QElapsedTimer timer;
    timer.start();

    while (manager.checking() && timer.elapsed() < 3000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 50);
        QThread::msleep(10);
    }

    if (manager.checking() || !manager.errorMessage().isEmpty()) {
        return false;
    }

    Q_UNUSED(fileContents);

    manager.downloadAsset(0);

    return manager.downloading();
}

QString downloadedFilePath(const QString &fileName)
{
    return QStandardPaths::writableLocation(
               QStandardPaths::AppLocalDataLocation
               )
           + QStringLiteral("/updates/")
           + fileName;
}

void removeDownloadedFile(const QString &fileName)
{
    QFile::remove(downloadedFilePath(fileName));
}

} // namespace

void UpdateManagerTest::detectsNewerRelease()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    QSignalSpy versionSpy(&manager, &UpdateManager::latestVersionChanged);
    QSignalSpy availabilitySpy(
        &manager,
        &UpdateManager::updateAvailableChanged
        );

    manager.checkForUpdates();

    QVERIFY(manager.checking());

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(
            QStringLiteral("v0.2.0"),
            QStringLiteral("New features and fixes"),
            QStringLiteral(
                "https://github.com/Posadowski/HeatControl/releases/tag/v0.2.0"
                )
            )
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QCOMPARE(manager.currentVersion(), QStringLiteral("0.1.1"));
    QCOMPARE(manager.latestVersion(), QStringLiteral("v0.2.0"));
    QCOMPARE(manager.releaseNotes(), QStringLiteral("New features and fixes"));

    QVERIFY(manager.updateAvailable());
    QVERIFY(manager.errorMessage().isEmpty());

    QCOMPARE(versionSpy.count(), 1);
    QCOMPARE(availabilitySpy.count(), 1);
}

void UpdateManagerTest::doesNotReportUpdateForSameVersion()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(QStringLiteral("v0.1.1"))
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QCOMPARE(manager.latestVersion(), QStringLiteral("v0.1.1"));
    QVERIFY(!manager.updateAvailable());
    QVERIFY(manager.errorMessage().isEmpty());
}

void UpdateManagerTest::comparesVersionsNumerically()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.9.0"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(QStringLiteral("v0.10.0"))
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QCOMPARE(manager.latestVersion(), QStringLiteral("v0.10.0"));
    QVERIFY(manager.updateAvailable());
}

void UpdateManagerTest::rejectsInvalidJson()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        QByteArrayLiteral("{ invalid json")
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.latestVersion().isEmpty());
    QVERIFY(!manager.updateAvailable());
}

void UpdateManagerTest::rejectsInvalidReleaseVersion()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(QStringLiteral("not-a-version"))
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.latestVersion().isEmpty());
    QVERIFY(!manager.updateAvailable());
}

void UpdateManagerTest::handlesHttpError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        500,
        QByteArrayLiteral("{\"message\":\"Internal Server Error\"}")
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.latestVersion().isEmpty());
    QVERIFY(!manager.updateAvailable());
}

void UpdateManagerTest::parsesReleaseAssets()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    QJsonArray assets;

    assets.append(createAsset(
        QStringLiteral("HeatControl-Windows.zip"),
        QStringLiteral("https://example.com/HeatControl-Windows.zip"),
        102400,
        QStringLiteral("sha256:abc123")
        ));

    assets.append(createAsset(
        QStringLiteral("HeatControl-Android.apk"),
        QStringLiteral("https://example.com/HeatControl-Android.apk"),
        204800,
        QStringLiteral("sha256:def456")
        ));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    QSignalSpy releaseInfoSpy(
        &manager,
        &UpdateManager::releaseInfoChanged
        );

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(
            QStringLiteral("v0.2.0"),
            QStringLiteral("Release notes"),
            QStringLiteral("https://example.com/release"),
            assets
            )
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    const QVariantList result = manager.assets();

    QCOMPARE(result.size(), 2);

    QCOMPARE(
        result.at(0).toMap().value("name").toString(),
        QStringLiteral("HeatControl-Windows.zip")
        );

    QCOMPARE(
        result.at(0).toMap().value("downloadUrl").toUrl(),
        QUrl(QStringLiteral("https://example.com/HeatControl-Windows.zip"))
        );

    QCOMPARE(
        result.at(0).toMap().value("size").toLongLong(),
        qint64(102400)
        );

    QCOMPARE(
        result.at(0).toMap().value("digest").toString(),
        QStringLiteral("sha256:abc123")
        );

    QCOMPARE(
        result.at(1).toMap().value("name").toString(),
        QStringLiteral("HeatControl-Android.apk")
        );

    QCOMPARE(releaseInfoSpy.count(), 1);
}

void UpdateManagerTest::ignoresInvalidAssets()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    QJsonArray assets;

    assets.append(createAsset(
        QStringLiteral("missing-url.zip"),
        QString(),
        1024,
        QString()
        ));

    assets.append(createAsset(
        QStringLiteral("invalid-scheme.zip"),
        QStringLiteral("http://example.com/file.zip"),
        1024,
        QString()
        ));

    assets.append(createAsset(
        QString(),
        QStringLiteral("https://example.com/file.zip"),
        1024,
        QString()
        ));

    assets.append(createAsset(
        QStringLiteral("valid.zip"),
        QStringLiteral("https://example.com/valid.zip"),
        1024,
        QStringLiteral("sha256:123")
        ));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(
            QStringLiteral("v0.2.0"),
            QStringLiteral("Release notes"),
            QStringLiteral("https://example.com/release"),
            assets
            )
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    const QVariantList result = manager.assets();

    QCOMPARE(result.size(), 1);

    QCOMPARE(
        result.first().toMap().value("name").toString(),
        QStringLiteral("valid.zip")
        );
}

void UpdateManagerTest::handlesEmptyAssetsList()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(QStringLiteral("v0.2.0"))
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QVERIFY(manager.assets().isEmpty());
    QVERIFY(manager.updateAvailable());
}

void UpdateManagerTest::downloadsAndVerifiesAsset()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents =
        QByteArrayLiteral("HeatControl test update file");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    const QString fileName = QStringLiteral("test-download.zip");
    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QSignalSpy finishedSpy(
        &manager,
        &UpdateManager::downloadFinished
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QCOMPARE(finishedSpy.count(), 1);
    QCOMPARE(manager.downloadProgress(), 100);
    QVERIFY(manager.errorMessage().isEmpty());

    const QString path = manager.downloadedFilePath();

    QVERIFY(!path.isEmpty());
    QCOMPARE(path, downloadedFilePath(fileName));

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), contents);

    file.close();
    removeDownloadedFile(fileName);
}

void UpdateManagerTest::rejectsDownloadWithInvalidDigest()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents = QByteArrayLiteral("Incorrect digest");
    const QString fileName = QStringLiteral("test-invalid-digest.zip");

    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        QStringLiteral("sha256:00000000000000000000000000000000"),
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
    QVERIFY(!QFile::exists(downloadedFilePath(fileName)));
}

void UpdateManagerTest::rejectsDownloadWithInvalidSize()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents = QByteArrayLiteral("Wrong file size");
    const QString fileName = QStringLiteral("test-invalid-size.zip");

    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        QString(),
        contents.size() + 10
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
    QVERIFY(!QFile::exists(downloadedFilePath(fileName)));
}

void UpdateManagerTest::rejectsDownloadExceedingExpectedSize()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents =
        QByteArrayLiteral("This file is larger than expected");

    const QString fileName =
        QStringLiteral("test-oversized-download.zip");

    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        QString(),
        contents.size() - 5
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
    QVERIFY(!QFile::exists(downloadedFilePath(fileName)));
}

void UpdateManagerTest::handlesDownloadHttpError()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents = QByteArrayLiteral("Not found");
    const QString fileName = QStringLiteral("test-http-error.zip");

    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        QString(),
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 500, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
    QVERIFY(!QFile::exists(downloadedFilePath(fileName)));
}

void UpdateManagerTest::rejectsInvalidDownloadIndex()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    UpdateManager manager(
        serverUrl(server),
        QStringLiteral("0.1.1")
        );

    manager.downloadAsset(-1);

    QVERIFY(!manager.downloading());
    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
}

void UpdateManagerTest::selectsPlatformAsset()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    QJsonArray assets;

    assets.append(createAsset(
        QStringLiteral("HeatControl-Android.apk"),
        QStringLiteral("https://example.com/android.apk"),
        1024,
        QString()
        ));

    assets.append(createAsset(
        QStringLiteral("HeatControl-Linux-x64.AppImage"),
        QStringLiteral("https://example.com/linux.AppImage"),
        2048,
        QString()
        ));

    assets.append(createAsset(
        QStringLiteral("HeatControl-Windows-x64.zip"),
        QStringLiteral("https://example.com/windows.zip"),
        3072,
        QString()
        ));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(
            QStringLiteral("v0.2.0"),
            QStringLiteral("Release notes"),
            QStringLiteral("https://example.com/release"),
            assets
            )
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    const int index = manager.platformAssetIndex();

#ifdef Q_OS_ANDROID
    QCOMPARE(index, 0);
    QCOMPARE(
        manager.assets().at(index).toMap().value("name").toString(),
        QStringLiteral("HeatControl-Android.apk")
        );
#elif defined(Q_OS_WIN)
    QCOMPARE(index, 2);
    QCOMPARE(
        manager.assets().at(index).toMap().value("name").toString(),
        QStringLiteral("HeatControl-Windows-x64.zip")
        );
#elif defined(Q_OS_LINUX)
    QCOMPARE(index, 1);
    QCOMPARE(
        manager.assets().at(index).toMap().value("name").toString(),
        QStringLiteral("HeatControl-Linux-x64.AppImage")
        );
#else
    QCOMPARE(index, -1);
#endif
}

void UpdateManagerTest::returnsMinusOneWhenPlatformAssetIsMissing()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    QJsonArray assets;

    assets.append(createAsset(
        QStringLiteral("HeatControl-Other-Platform.zip"),
        QStringLiteral("https://example.com/other.zip"),
        1024,
        QString()
        ));

    UpdateManager manager(serverUrl(server), QStringLiteral("0.1.1"));

    manager.checkForUpdates();

    QVERIFY(sendResponse(
        server,
        200,
        createReleaseResponse(
            QStringLiteral("v0.2.0"),
            QStringLiteral("Release notes"),
            QStringLiteral("https://example.com/release"),
            assets
            )
        ));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.checking(), 3000);

    QCOMPARE(manager.platformAssetIndex(), -1);
}

void UpdateManagerTest::installUpdateWithoutDownloadedAsset()
{
    UpdateManager manager(
        QUrl(QStringLiteral("https://example.com/releases/latest")),
        QStringLiteral("0.1.1")
        );

    manager.installUpdate();

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath().isEmpty());
    QVERIFY(!manager.downloading());
}

void UpdateManagerTest::installUpdateRejectsMissingDownloadedFile()
{
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents =
        QByteArrayLiteral("HeatControl test update file");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    const QString fileName =
        QStringLiteral("test-install-missing-file.zip");

    removeDownloadedFile(fileName);

    UpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    const QString path = manager.downloadedFilePath();

    QVERIFY(!path.isEmpty());
    QVERIFY(QFile::exists(path));

    QVERIFY(QFile::remove(path));
    QVERIFY(!QFile::exists(path));

    manager.installUpdate();

    QVERIFY(!manager.errorMessage().isEmpty());
    QVERIFY(manager.downloadedFilePath() == path);
    QVERIFY(!manager.downloading());
}

void UpdateManagerTest::installUpdateStartsInstallerAndQuits()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    QSKIP("External installer tests are not applicable on this platform.");
#endif
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString fileName =
        QStringLiteral("test-install-success.zip");

    const QString updaterFileName =
#ifdef Q_OS_WIN
        QStringLiteral("HeatControlUpdater.exe");
#else
        QStringLiteral("HeatControlLinuxUpdater");
#endif

    const QString installedFileName =
#ifdef Q_OS_WIN
        QStringLiteral("HeatControl.exe");
#else
        QStringLiteral("HeatControl.AppImage");
#endif

    const QString updaterPath =
        temporaryDirectory.filePath(updaterFileName);

    const QString installedPath =
        temporaryDirectory.filePath(installedFileName);

    QVERIFY(createExecutableFile(updaterPath));
    QVERIFY(createExecutableFile(installedPath));

    const QByteArray contents =
        QByteArrayLiteral("HeatControl test update file");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    removeDownloadedFile(fileName);

    TestUpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    manager.testUpdaterPath = updaterPath;
    manager.testInstalledApplicationPath = installedPath;

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    const QString downloadedPath = manager.downloadedFilePath();

    QVERIFY(!downloadedPath.isEmpty());
    QVERIFY(QFile::exists(downloadedPath));

    manager.installUpdate();

    QVERIFY(manager.errorMessage().isEmpty());
    QVERIFY(manager.installerStarted);
    QVERIFY(manager.applicationQuit);

    QCOMPARE(manager.startedProgram, updaterPath);
    QCOMPARE(manager.startedArguments.size(), 3);

    QCOMPARE(
        manager.startedArguments.at(0),
        QString::number(QCoreApplication::applicationPid())
        );

    QCOMPARE(
        manager.startedArguments.at(1),
        QFileInfo(downloadedPath).absoluteFilePath()
        );

    QCOMPARE(
        manager.startedArguments.at(2),
        installedPath
        );

    removeDownloadedFile(fileName);
}

void UpdateManagerTest::installUpdateHandlesInstallerStartFailure()
{
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
    QSKIP("External installer tests are not applicable on this platform.");
#endif
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    QTemporaryDir temporaryDirectory;
    QVERIFY(temporaryDirectory.isValid());

    const QString updaterFileName =
#ifdef Q_OS_WIN
        QStringLiteral("HeatControlUpdater.exe");
#else
        QStringLiteral("HeatControlLinuxUpdater");
#endif

    const QString installedFileName =
#ifdef Q_OS_WIN
        QStringLiteral("HeatControl.exe");
#else
        QStringLiteral("HeatControl.AppImage");
#endif

    const QString updaterPath =
        temporaryDirectory.filePath(updaterFileName);

    const QString installedPath =
        temporaryDirectory.filePath(installedFileName);

    QVERIFY(createExecutableFile(updaterPath));
    QVERIFY(createExecutableFile(installedPath));

    const QString fileName =
        QStringLiteral("test-install-failure.zip");

    const QByteArray contents =
        QByteArrayLiteral("HeatControl test update file");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    removeDownloadedFile(fileName);

    TestUpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.1.1")
        );

    manager.testUpdaterPath = updaterPath;
    manager.testInstalledApplicationPath = installedPath;
    manager.installerStartResult = false;

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    QVERIFY(!manager.downloadedFilePath().isEmpty());

    manager.installUpdate();

    QVERIFY(manager.installerStarted);
    QVERIFY(!manager.applicationQuit);
    QVERIFY(!manager.errorMessage().isEmpty());

    QCOMPARE(
        manager.errorMessage(),
        QStringLiteral("Unable to start the update installer.")
        );

    removeDownloadedFile(fileName);
}

void UpdateManagerTest::updaterPathRequiresAppImageEnvironment()
{
#ifdef Q_OS_LINUX
    const bool hadAppImage = qEnvironmentVariableIsSet("APPIMAGE");
    const QByteArray originalAppImage = qgetenv("APPIMAGE");

    qunsetenv("APPIMAGE");

    TestUpdateManager manager;

    QCOMPARE(manager.actualUpdaterPath(), QString());

    if (hadAppImage) {
        qputenv("APPIMAGE", originalAppImage);
    } else {
        qunsetenv("APPIMAGE");
    }
#else
    QSKIP("This test is only applicable on Linux.");
#endif
}

void UpdateManagerTest::updaterPathUsesApplicationDirectory()
{
#if defined(Q_OS_WIN) || defined(Q_OS_LINUX)
#ifdef Q_OS_LINUX
    const bool hadAppImage = qEnvironmentVariableIsSet("APPIMAGE");
    const QByteArray originalAppImage = qgetenv("APPIMAGE");

    qputenv("APPIMAGE", "/tmp/HeatControl.AppImage");
#endif

    TestUpdateManager manager;

    QString expectedFileName;

#ifdef Q_OS_WIN
    expectedFileName = "HeatControlUpdater.exe";
#else
    expectedFileName = "HeatControlLinuxUpdater";
#endif

    const QString expectedPath = QDir(
                                     QCoreApplication::applicationDirPath()
                                     ).filePath(expectedFileName);

    QCOMPARE(manager.actualUpdaterPath(), expectedPath);

#ifdef Q_OS_LINUX
    if (hadAppImage) {
        qputenv("APPIMAGE", originalAppImage);
    } else {
        qunsetenv("APPIMAGE");
    }
#endif
#else
    QSKIP("No updater is implemented for this platform.");
#endif
}

void UpdateManagerTest::installedApplicationPathUsesAppImageEnvironment()
{
#ifdef Q_OS_LINUX
    const bool hadAppImage = qEnvironmentVariableIsSet("APPIMAGE");
    const QByteArray originalAppImage = qgetenv("APPIMAGE");

    const QString expectedPath = "/tmp/HeatControl.AppImage";
    qputenv("APPIMAGE", expectedPath.toUtf8());

    TestUpdateManager manager;

    QCOMPARE(
        manager.actualInstalledApplicationPath(),
        expectedPath
        );

    if (hadAppImage) {
        qputenv("APPIMAGE", originalAppImage);
    } else {
        qunsetenv("APPIMAGE");
    }
#else
    QSKIP("This test is only applicable on Linux.");
#endif
}

void UpdateManagerTest::installUpdateOpensAndroidPackageInstaller()
{
#ifndef Q_OS_ANDROID
    QSKIP("This test is only applicable on Android.");
#else
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents =
        QByteArrayLiteral("HeatControl Android test APK");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    const QString fileName =
        QStringLiteral("test-android-install-success.apk");

    removeDownloadedFile(fileName);

    TestUpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.2.0")
        );

    manager.androidInstallerOpenResult = true;

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    const QString downloadedPath = manager.downloadedFilePath();

    QVERIFY(!downloadedPath.isEmpty());
    QVERIFY(QFile::exists(downloadedPath));

    manager.installUpdate();

    QVERIFY(manager.androidInstallerOpened);

    QCOMPARE(
        manager.androidInstallerUrl,
        QUrl::fromLocalFile(
            QFileInfo(downloadedPath).absoluteFilePath()
            )
        );

    QVERIFY(manager.errorMessage().isEmpty());

    QVERIFY(!manager.installerStarted);
    QVERIFY(!manager.applicationQuit);

    QVERIFY(QFile::exists(downloadedPath));

    removeDownloadedFile(fileName);
#endif
}

void UpdateManagerTest::installUpdateHandlesAndroidInstallerOpenFailure()
{
#ifndef Q_OS_ANDROID
    QSKIP("This test is only applicable on Android.");
#else
    QTcpServer releaseServer;
    QTcpServer fileServer;

    QVERIFY(releaseServer.listen(QHostAddress::LocalHost, 0));
    QVERIFY(fileServer.listen(QHostAddress::LocalHost, 0));

    const QByteArray contents =
        QByteArrayLiteral("HeatControl Android test APK");

    const QString digest = QStringLiteral("sha256:")
                           + QString::fromLatin1(
                               QCryptographicHash::hash(
                                   contents,
                                   QCryptographicHash::Sha256
                                   ).toHex()
                               );

    const QString fileName =
        QStringLiteral("test-android-install-failure.apk");

    removeDownloadedFile(fileName);

    TestUpdateManager manager(
        serverUrl(releaseServer),
        QStringLiteral("0.2.0")
        );

    manager.androidInstallerOpenResult = false;

    QVERIFY(prepareDownload(
        manager,
        releaseServer,
        fileServer,
        fileName,
        contents,
        digest,
        contents.size()
        ));

    QVERIFY(sendResponse(fileServer, 200, contents));

    QTRY_VERIFY_WITH_TIMEOUT(!manager.downloading(), 3000);

    const QString downloadedPath = manager.downloadedFilePath();

    QVERIFY(!downloadedPath.isEmpty());
    QVERIFY(QFile::exists(downloadedPath));

    manager.installUpdate();

    QVERIFY(manager.androidInstallerOpened);

    QCOMPARE(
        manager.androidInstallerUrl,
        QUrl::fromLocalFile(
            QFileInfo(downloadedPath).absoluteFilePath()
            )
        );

    QCOMPARE(
        manager.errorMessage(),
        QStringLiteral("Unable to open the Android package installer.")
        );

    QVERIFY(!manager.installerStarted);
    QVERIFY(!manager.applicationQuit);

    QCOMPARE(manager.downloadedFilePath(), downloadedPath);
    QVERIFY(QFile::exists(downloadedPath));

    removeDownloadedFile(fileName);
#endif
}


int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    UpdateManagerTest test;
    return QTest::qExec(&test, argc, argv);
}
