#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include "DeviceStatus.h"
#include "IDeviceClient.h"

class Esp32Client : public IDeviceClient
{
    Q_OBJECT

public:
    explicit Esp32Client(QObject *parent = nullptr);

    void requestStatus() override;
private:
    QNetworkAccessManager m_networkManager;
    QNetworkRequest m_request;
    DeviceStatus m_status;
    bool m_requestPending = false;
};
