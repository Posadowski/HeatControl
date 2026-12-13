#pragma once

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QUrl>

#include "DeviceStatus.h"
#include "IDeviceClient.h"

class Esp32Client : public IDeviceClient
{
    Q_OBJECT

public:
    explicit Esp32Client(
        const QUrl &baseUrl = QUrl("http://192.168.1.100"),
        QObject *parent = nullptr
        );

    void requestStatus() override;

private:
    QNetworkAccessManager m_networkManager;
    QUrl m_baseUrl;
    DeviceStatus m_status;
    bool m_requestPending = false;
};