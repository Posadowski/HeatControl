#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QVersionNumber>
#include <QVector>
#include <QUrl>
#include <QVariantList>
#include <QSaveFile>
#include <QCryptographicHash>

#include <memory>

struct ReleaseAsset
{
    QString name;
    QUrl downloadUrl;
    qint64 size = 0;
    QString digest;
};

class UpdateManager : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString currentVersion READ currentVersion CONSTANT)
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY latestVersionChanged)
    Q_PROPERTY(QString releaseNotes READ releaseNotes NOTIFY releaseInfoChanged)
    Q_PROPERTY(QString releaseUrl READ releaseUrl NOTIFY releaseInfoChanged)
    Q_PROPERTY(bool updateAvailable READ updateAvailable NOTIFY updateAvailableChanged)
    Q_PROPERTY(bool checking READ checking NOTIFY checkingChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QVariantList assets READ assets NOTIFY releaseInfoChanged)

    Q_PROPERTY(bool downloading READ downloading NOTIFY downloadingChanged)
    Q_PROPERTY(int downloadProgress READ downloadProgress NOTIFY downloadProgressChanged)
    Q_PROPERTY(QString downloadedFilePath READ downloadedFilePath NOTIFY downloadedFilePathChanged)
    Q_PROPERTY(int platformAssetIndex READ platformAssetIndex NOTIFY releaseInfoChanged)

public:
    explicit UpdateManager(QObject *parent = nullptr);

    UpdateManager(
        const QUrl &apiUrl,
        const QString &currentVersion,
        QObject *parent = nullptr
        );

    QString currentVersion() const;
    QString latestVersion() const;
    QString releaseNotes() const;
    QString releaseUrl() const;

    bool updateAvailable() const;
    bool checking() const;
    QString errorMessage() const;

    QVariantList assets() const;
    int platformAssetIndex() const;

    bool downloading() const;
    int downloadProgress() const;
    QString downloadedFilePath() const;

    Q_INVOKABLE void checkForUpdates();
    Q_INVOKABLE void downloadAsset(int index);
    Q_INVOKABLE void installUpdate();

signals:
    void latestVersionChanged();
    void releaseInfoChanged();
    void updateAvailableChanged();
    void checkingChanged();
    void errorMessageChanged();

    void downloadingChanged();
    void downloadProgressChanged();
    void downloadedFilePathChanged();
    void downloadFinished();

protected:
    virtual QString updaterPath() const;
    virtual QString installedApplicationPath() const;
    virtual bool startInstaller(
        const QString &program,
        const QStringList &arguments
        );
    virtual void quitApplication();
#ifdef Q_OS_ANDROID
    virtual bool openAndroidPackageInstaller(const QUrl &url);
#endif

private slots:
    void handleReply();
    void handleDownloadReadyRead();
    void handleDownloadProgress(qint64 received, qint64 total);
    void handleDownloadFinished();

private:
    void setChecking(bool checking);
    void setErrorMessage(const QString &message);
    void setDownloading(bool downloading);
    void setDownloadProgress(int progress);
    void setDownloadedFilePath(const QString &path);

    void failDownload(const QString &message);

    QNetworkAccessManager m_networkManager;

    QString m_currentVersion;
    QString m_latestVersion;
    QString m_releaseNotes;
    QString m_releaseUrl;
    QString m_errorMessage;

    QVersionNumber m_currentVersionNumber;
    QVersionNumber m_latestVersionNumber;

    bool m_updateAvailable = false;
    bool m_checking = false;
    bool m_downloading = false;

    int m_downloadProgress = 0;

    QUrl m_apiUrl;
    QVector<ReleaseAsset> m_assets;

    QNetworkReply *m_downloadReply = nullptr;
    QSaveFile *m_downloadFile = nullptr;
    std::unique_ptr<QCryptographicHash> m_downloadHash;

    qint64 m_expectedDownloadSize = 0;
    QString m_expectedDigest;
    QString m_downloadedFilePath;
};
