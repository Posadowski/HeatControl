#include "src/update/UpdateManager.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QVariantList>
#include <QVariantMap>
#include <QHostAddress>
#include <QCoreApplication>
#include <QProcess>
#include <QProcessEnvironment>
#include <QDesktopServices>
#include <QUrl>

#ifndef HEATCONTROL_VERSION
#define HEATCONTROL_VERSION "0.0.0"
#endif

namespace {

const QUrl &latestReleaseApiUrl()
{
    static const QUrl url(QStringLiteral(
        "https://api.github.com/repos/Posadowski/HeatControl/releases/latest"));
    return url;
}

QVersionNumber parseVersion(const QString &version)
{
    QString normalized = version.trimmed();

    if (normalized.startsWith('v', Qt::CaseInsensitive)) {
        normalized.remove(0, 1);
    }

    qsizetype suffixIndex = 0;
    const QVersionNumber parsed =
        QVersionNumber::fromString(normalized, &suffixIndex);

    if (parsed.isNull() || suffixIndex != normalized.size()) {
        return {};
    }

    return parsed;
}

} // namespace

UpdateManager::UpdateManager(QObject *parent)
    : UpdateManager(
          latestReleaseApiUrl(),
          QStringLiteral(HEATCONTROL_VERSION),
          parent
          )
{
}

UpdateManager::UpdateManager(
    const QUrl &apiUrl,
    const QString &currentVersion,
    QObject *parent
    )
    : QObject(parent),
    m_apiUrl(apiUrl),
    m_currentVersion(currentVersion),
    m_currentVersionNumber(parseVersion(m_currentVersion))
{
}

QString UpdateManager::currentVersion() const
{
    return m_currentVersion;
}

QString UpdateManager::latestVersion() const
{
    return m_latestVersion;
}

QString UpdateManager::releaseNotes() const
{
    return m_releaseNotes;
}

QString UpdateManager::releaseUrl() const
{
    return m_releaseUrl;
}

bool UpdateManager::updateAvailable() const
{
    return m_updateAvailable;
}

bool UpdateManager::checking() const
{
    return m_checking;
}

QString UpdateManager::errorMessage() const
{
    return m_errorMessage;
}

QVariantList UpdateManager::assets() const
{
    QVariantList result;
    result.reserve(m_assets.size());

    for (const ReleaseAsset &asset : m_assets) {
        QVariantMap item;
        item.insert("name", asset.name);
        item.insert("downloadUrl", asset.downloadUrl);
        item.insert("size", asset.size);
        item.insert("digest", asset.digest);

        result.append(item);
    }

    return result;
}

int UpdateManager::platformAssetIndex() const
{
    QString expectedAssetName;

#if defined(Q_OS_ANDROID)
    expectedAssetName = QStringLiteral(
        "HeatControl-Android.apk"
        );
#elif defined(Q_OS_WIN)
    expectedAssetName = QStringLiteral(
        "HeatControl-Windows-x64.zip"
        );
#elif defined(Q_OS_LINUX)
    expectedAssetName = QStringLiteral(
        "HeatControl-Linux-x64.AppImage"
        );
#else
    return -1;
#endif

    for (int i = 0; i < m_assets.size(); ++i) {
        if (m_assets.at(i).name == expectedAssetName) {
            return i;
        }
    }

    return -1;
}

bool UpdateManager::downloading() const
{
    return m_downloading;
}

int UpdateManager::downloadProgress() const
{
    return m_downloadProgress;
}

QString UpdateManager::downloadedFilePath() const
{
    return m_downloadedFilePath;
}

void UpdateManager::checkForUpdates()
{
    if (m_checking || m_downloading) {
        return;
    }

    setErrorMessage({});
    setChecking(true);

    QNetworkRequest request(m_apiUrl);
    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        QStringLiteral("HeatControl")
        );
    request.setRawHeader(
        "Accept",
        "application/vnd.github+json"
        );
    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::NoLessSafeRedirectPolicy
        );
    request.setTransferTimeout(15000);

    QNetworkReply *reply = m_networkManager.get(request);

    connect(
        reply,
        &QNetworkReply::finished,
        this,
        &UpdateManager::handleReply
        );
}

void UpdateManager::handleReply()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());

    if (!reply) {
        setErrorMessage(tr("Unable to process the update response."));
        setChecking(false);
        return;
    }

    const QByteArray responseData = reply->readAll();
    const QNetworkReply::NetworkError networkError = reply->error();
    const QString networkErrorMessage = reply->errorString();

    reply->deleteLater();

    if (networkError != QNetworkReply::NoError) {
        setErrorMessage(networkErrorMessage);
        setChecking(false);
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(responseData, &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject()) {
        setErrorMessage(tr("GitHub returned an invalid response."));
        setChecking(false);
        return;
    }

    const QJsonObject release = document.object();
    const QJsonValue assetsValue = release.value("assets");

    if (!assetsValue.isArray()) {
        setErrorMessage(tr("The release contains an invalid assets list."));
        setChecking(false);
        return;
    }

    QVector<ReleaseAsset> newAssets;
    const QJsonArray assetsArray = assetsValue.toArray();

    for (const QJsonValue &assetValue : assetsArray) {
        if (!assetValue.isObject()) {
            continue;
        }

        const QJsonObject assetObject = assetValue.toObject();

        const QString name = assetObject.value("name").toString();
        const QUrl downloadUrl(
            assetObject.value("browser_download_url").toString()
            );
        const QJsonValue sizeValue = assetObject.value("size");
        const QString digest = assetObject.value("digest").toString();

        const QHostAddress assetHost(downloadUrl.host());

        const bool isLocalAddress = assetHost.isLoopback();

        const bool isSecureUrl =
            downloadUrl.scheme() == QStringLiteral("https") ||
            (downloadUrl.scheme() == QStringLiteral("http") &&
             isLocalAddress);

        if (name.isEmpty() ||
            !downloadUrl.isValid() ||
            !isSecureUrl ||
            !sizeValue.isDouble()) {
            continue;
        }

        const double size = sizeValue.toDouble();

        if (size < 0 ||
            size >= 9223372036854775808.0 ||
            size != static_cast<double>(static_cast<qint64>(size))) {
            continue;
        }

        ReleaseAsset asset;
        asset.name = name;
        asset.downloadUrl = downloadUrl;
        asset.size = static_cast<qint64>(size);
        asset.digest = digest;

        newAssets.append(asset);
    }

    const QString tagName = release.value("tag_name").toString();
    const QString releaseNotes = release.value("body").toString();
    const QString releaseUrl = release.value("html_url").toString();

    if (tagName.isEmpty()) {
        setErrorMessage(tr("The release does not contain a version tag."));
        setChecking(false);
        return;
    }

    const QVersionNumber versionNumber = parseVersion(tagName);

    if (versionNumber.isNull()) {
        setErrorMessage(tr("The release version has an invalid format."));
        setChecking(false);
        return;
    }

    const bool versionChanged = m_latestVersion != tagName;
    bool assetsChanged = m_assets.size() != newAssets.size();

    if (!assetsChanged) {
        for (qsizetype i = 0; i < m_assets.size(); ++i) {
            const ReleaseAsset &oldAsset = m_assets.at(i);
            const ReleaseAsset &newAsset = newAssets.at(i);

            if (oldAsset.name != newAsset.name ||
                oldAsset.downloadUrl != newAsset.downloadUrl ||
                oldAsset.size != newAsset.size ||
                oldAsset.digest != newAsset.digest) {
                assetsChanged = true;
                break;
            }
        }
    }

    const bool releaseInfoHasChanged =
        versionChanged ||
        m_releaseNotes != releaseNotes ||
        m_releaseUrl != releaseUrl ||
        assetsChanged;

    m_latestVersion = tagName;
    m_latestVersionNumber = versionNumber;
    m_releaseNotes = releaseNotes;
    m_releaseUrl = releaseUrl;
    m_assets = newAssets;

    const bool newUpdateAvailable =
        !m_currentVersionNumber.isNull() &&
        QVersionNumber::compare(
            m_latestVersionNumber,
            m_currentVersionNumber
            ) > 0;

    const bool availabilityChanged =
        m_updateAvailable != newUpdateAvailable;

    m_updateAvailable = newUpdateAvailable;

    if (versionChanged) {
        emit latestVersionChanged();
    }

    if (releaseInfoHasChanged) {
        emit releaseInfoChanged();
    }

    if (availabilityChanged) {
        emit updateAvailableChanged();
    }

    setChecking(false);
}

void UpdateManager::downloadAsset(int index)
{
    if (m_downloading || m_checking) {
        return;
    }

    if (index < 0 || index >= m_assets.size()) {
        setErrorMessage(tr("Invalid update file selection."));
        return;
    }

    const ReleaseAsset &asset = m_assets.at(index);

    const QHostAddress downloadHost(asset.downloadUrl.host());

    const bool isLocalAddress = downloadHost.isLoopback();

    if (asset.downloadUrl.scheme() != QStringLiteral("https") &&
        !(asset.downloadUrl.scheme() == QStringLiteral("http") &&
          isLocalAddress)) {
        setErrorMessage(tr("The download URL is not secure."));
        return;
    }

    const QString fileName = QFileInfo(asset.name).fileName();

    if (fileName.isEmpty() ||
        fileName == QStringLiteral(".") ||
        fileName == QStringLiteral("..") ||
        fileName != asset.name ||
        fileName.contains('\\')) {
        setErrorMessage(tr("The update file has an invalid name."));
        return;
    }

    const QString dataDirectory =
        QStandardPaths::writableLocation(
            QStandardPaths::AppLocalDataLocation
            );

    if (dataDirectory.isEmpty()) {
        setErrorMessage(tr("Unable to locate the application data directory."));
        return;
    }

    const QString updateDirectory =
        dataDirectory + QStringLiteral("/updates");

    if (!QDir().mkpath(updateDirectory)) {
        setErrorMessage(tr("Unable to create the update directory."));
        return;
    }

    const QString filePath =
        updateDirectory + QStringLiteral("/") + fileName;

    m_downloadFile = new QSaveFile(filePath, this);

    if (!m_downloadFile->open(QIODevice::WriteOnly)) {
        delete m_downloadFile;
        m_downloadFile = nullptr;

        setErrorMessage(tr("Unable to create the update file."));
        return;
    }

    m_downloadHash = std::make_unique<QCryptographicHash>(
        QCryptographicHash::Sha256
        );

    m_expectedDownloadSize = asset.size;
    m_expectedDigest = asset.digest;

    setErrorMessage({});
    setDownloadedFilePath({});
    setDownloadProgress(0);
    setDownloading(true);

    QNetworkRequest request(asset.downloadUrl);

    request.setHeader(
        QNetworkRequest::UserAgentHeader,
        QStringLiteral("HeatControl")
        );

    request.setAttribute(
        QNetworkRequest::RedirectPolicyAttribute,
        QNetworkRequest::NoLessSafeRedirectPolicy
        );

    request.setTransferTimeout(30000);

    m_downloadReply = m_networkManager.get(request);

    connect(
        m_downloadReply,
        &QIODevice::readyRead,
        this,
        &UpdateManager::handleDownloadReadyRead
        );

    connect(
        m_downloadReply,
        &QNetworkReply::downloadProgress,
        this,
        &UpdateManager::handleDownloadProgress
        );

    connect(
        m_downloadReply,
        &QNetworkReply::finished,
        this,
        &UpdateManager::handleDownloadFinished
        );
}

void UpdateManager::handleDownloadReadyRead()
{
    if (!m_downloadReply ||
        !m_downloadFile ||
        !m_downloadHash) {
        return;
    }

    const QByteArray data = m_downloadReply->readAll();

    if (data.isEmpty()) {
        return;
    }

    if (data.size() > m_expectedDownloadSize - m_downloadFile->size()) {
        failDownload(tr("The downloaded file exceeds the expected size."));
        return;
    }

    if (m_downloadFile->write(data) != data.size()) {
        failDownload(tr("Unable to write the downloaded file."));
        return;
    }

    m_downloadHash->addData(data);
}

void UpdateManager::handleDownloadProgress(
    qint64 received,
    qint64 total
    )
{
    if (total <= 0) {
        return;
    }

    const qint64 percentage = received * 100 / total;

    const int progress = static_cast<int>(
        qBound<qint64>(0LL, percentage, 100LL)
        );

    setDownloadProgress(progress);
}

void UpdateManager::handleDownloadFinished()
{
    QNetworkReply *reply = m_downloadReply;

    if (!reply) {
        return;
    }

    handleDownloadReadyRead();

    if (!m_downloadReply) {
        reply->deleteLater();
        return;
    }

    const QNetworkReply::NetworkError networkError = reply->error();
    const QString networkErrorMessage = reply->errorString();

    reply->deleteLater();
    m_downloadReply = nullptr;

    if (networkError != QNetworkReply::NoError) {
        failDownload(networkErrorMessage);
        return;
    }

    const qint64 downloadedSize = m_downloadFile->size();

    if (downloadedSize != m_expectedDownloadSize) {
        failDownload(tr("The downloaded file has an unexpected size."));
        return;
    }

    const QByteArray actualDigest = m_downloadHash->result().toHex();

    if (!m_expectedDigest.isEmpty()) {
        const QString prefix = QStringLiteral("sha256:");

        if (!m_expectedDigest.startsWith(
                prefix,
                Qt::CaseInsensitive
                )) {
            failDownload(tr("The update uses an unsupported digest format."));
            return;
        }

        const QByteArray expectedDigest =
            m_expectedDigest.mid(prefix.size()).toLatin1().toLower();

        if (actualDigest != expectedDigest) {
            failDownload(tr("The downloaded file failed SHA-256 verification."));
            return;
        }
    }

    if (!m_downloadFile->commit()) {
        failDownload(tr("Unable to save the downloaded update."));
        return;
    }

    m_downloadHash.reset();

    const QString completedPath = m_downloadFile->fileName();

    delete m_downloadFile;
    m_downloadFile = nullptr;

    setDownloadedFilePath(completedPath);
    setDownloadProgress(100);
    setDownloading(false);

    emit downloadFinished();
}

void UpdateManager::failDownload(const QString &message)
{
    if (m_downloadReply) {
        QNetworkReply *reply = m_downloadReply;
        m_downloadReply = nullptr;

        disconnect(reply, nullptr, this, nullptr);
        reply->abort();
        reply->deleteLater();
    }

    if (m_downloadFile) {
        m_downloadFile->cancelWriting();
        delete m_downloadFile;
        m_downloadFile = nullptr;
    }

    m_downloadHash.reset();

    setDownloadedFilePath({});
    setDownloadProgress(0);
    setDownloading(false);
    setErrorMessage(message);
}

void UpdateManager::setChecking(bool checking)
{
    if (m_checking == checking) {
        return;
    }

    m_checking = checking;
    emit checkingChanged();
}

void UpdateManager::setErrorMessage(const QString &message)
{
    if (m_errorMessage == message) {
        return;
    }

    m_errorMessage = message;
    emit errorMessageChanged();
}

void UpdateManager::setDownloading(bool downloading)
{
    if (m_downloading == downloading) {
        return;
    }

    m_downloading = downloading;
    emit downloadingChanged();
}

void UpdateManager::setDownloadProgress(int progress)
{
    if (m_downloadProgress == progress) {
        return;
    }

    m_downloadProgress = progress;
    emit downloadProgressChanged();
}

void UpdateManager::setDownloadedFilePath(const QString &path)
{
    if (m_downloadedFilePath == path) {
        return;
    }

    m_downloadedFilePath = path;
    emit downloadedFilePathChanged();
}

QString UpdateManager::installedApplicationPath() const
{
#if defined(Q_OS_LINUX)
    return qEnvironmentVariable("APPIMAGE");

#elif defined(Q_OS_WIN)
    return QCoreApplication::applicationFilePath();

#else
    return {};
#endif
}

QString UpdateManager::updaterPath() const
{
#if defined(Q_OS_LINUX)
    if (qEnvironmentVariableIsEmpty("APPIMAGE")) {
        return {};
    }

    return QDir(QCoreApplication::applicationDirPath())
        .filePath("HeatControlLinuxUpdater");

#elif defined(Q_OS_WIN)
    return QDir(QCoreApplication::applicationDirPath())
        .filePath("HeatControlUpdater.exe");
#else
    return {};
#endif
}

bool UpdateManager::startInstaller(
    const QString &program,
    const QStringList &arguments
    )
{
#if defined(Q_OS_WIN) || (defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID))
    return QProcess::startDetached(program, arguments);
#else
    Q_UNUSED(program);
    Q_UNUSED(arguments);
    return false;
#endif
}

void UpdateManager::quitApplication()
{
    QCoreApplication::quit();
}

#ifdef Q_OS_ANDROID
bool UpdateManager::openAndroidPackageInstaller(const QUrl &url)
{
    return QDesktopServices::openUrl(url);
}
#endif

void UpdateManager::installUpdate()
{
    if (m_downloading || m_downloadedFilePath.isEmpty()) {
        setErrorMessage(tr("No downloaded update is available."));
        return;
    }

    const QFileInfo downloadedInfo(m_downloadedFilePath);

    if (!downloadedInfo.exists()
        || !downloadedInfo.isFile()
        || downloadedInfo.isSymLink()
        || !downloadedInfo.isReadable()) {
        setErrorMessage(tr("The downloaded update file is not accessible."));
        return;
    }

#if defined(Q_OS_ANDROID)

    if (!openAndroidPackageInstaller(
            QUrl::fromLocalFile(downloadedInfo.absoluteFilePath()))) {
        setErrorMessage(
            tr("Unable to open the Android package installer.")
            );
        return;
    }

    setErrorMessage({});
    return;

#elif defined(Q_OS_LINUX)

    const QString installedApplicationPath =
        this->installedApplicationPath();

    if (installedApplicationPath.isEmpty()) {
        setErrorMessage(
            tr("Automatic installation is only available when running as an AppImage.")
            );
        return;
    }

    const QFileInfo installedInfo(installedApplicationPath);

    if (!installedInfo.exists()
        || !installedInfo.isFile()
        || installedInfo.isSymLink()
        || !installedInfo.isExecutable()) {
        setErrorMessage(tr("The installed AppImage is not accessible."));
        return;
    }

    const QString updaterPath = this->updaterPath();

    const QFileInfo updaterInfo(updaterPath);

    if (!updaterInfo.exists()
        || !updaterInfo.isFile()
        || !updaterInfo.isExecutable()) {
        setErrorMessage(tr("The Linux update installer was not found."));
        return;
    }

#elif defined(Q_OS_WIN)

    const QString installedApplicationPath =
        this->installedApplicationPath();

    const QFileInfo installedInfo(installedApplicationPath);

    if (!installedInfo.exists()
        || !installedInfo.isFile()) {
        setErrorMessage(tr("The installed application is not accessible."));
        return;
    }

    const QString updaterPath = this->updaterPath();

    const QFileInfo updaterInfo(updaterPath);

    if (!updaterInfo.exists()
        || !updaterInfo.isFile()
        || !updaterInfo.isExecutable()) {
        setErrorMessage(tr("The Windows update installer was not found."));
        return;
    }

#else

    setErrorMessage(
        tr("Automatic installation is not supported on this platform.")
        );
    return;

#endif

#if defined(Q_OS_WIN) || (defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID))

    const QStringList arguments = {
        QString::number(QCoreApplication::applicationPid()),
        downloadedInfo.absoluteFilePath(),
        installedApplicationPath
    };

    setErrorMessage({});

    if (!startInstaller(updaterPath, arguments)) {
        setErrorMessage(tr("Unable to start the update installer."));
        return;
    }

    quitApplication();

#endif
}
