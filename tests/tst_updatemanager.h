#pragma once

#include <QObject>

class UpdateManagerTest : public QObject
{
    Q_OBJECT

private slots:
    void detectsNewerRelease();
    void doesNotReportUpdateForSameVersion();
    void comparesVersionsNumerically();
    void rejectsInvalidJson();
    void rejectsInvalidReleaseVersion();
    void handlesHttpError();
    void parsesReleaseAssets();
    void ignoresInvalidAssets();
    void handlesEmptyAssetsList();
    void downloadsAndVerifiesAsset();
    void rejectsDownloadWithInvalidDigest();
    void rejectsDownloadWithInvalidSize();
    void rejectsDownloadExceedingExpectedSize();
    void handlesDownloadHttpError();
    void rejectsInvalidDownloadIndex();
    void selectsPlatformAsset();
    void returnsMinusOneWhenPlatformAssetIsMissing();
    void installUpdateWithoutDownloadedAsset();
    void installUpdateRejectsMissingDownloadedFile();
    void installUpdateStartsInstallerAndQuits();
    void installUpdateHandlesInstallerStartFailure();
    void updaterPathRequiresAppImageEnvironment();
    void updaterPathUsesApplicationDirectory();
    void installedApplicationPathUsesAppImageEnvironment();
    void installUpdateOpensAndroidPackageInstaller();
    void installUpdateHandlesAndroidInstallerOpenFailure();
};
