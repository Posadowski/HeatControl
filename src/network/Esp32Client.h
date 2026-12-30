#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <QUrl>
#include <QTimer>
#include "DeviceStatus.h"
#include "IDeviceClient.h"

class Esp32Client : public IDeviceClient
{
    Q_OBJECT

public:
    explicit Esp32Client(
        const QUrl &baseUrl = QUrl("http://192.168.1.100"),
        const int timeout = 5000,
        QObject *parent = nullptr
        );

    void requestStatus() override;
    void startHeater() override;
    void stopHeater() override;
    void setTargetTemperature(double temperature) override;

    int timeout() const;
private:
    enum class CommandType {
        Start,
        Stop,
        SetTarget
    };

    void sendCommand(
        const QString &path,
        const QByteArray &body,
        CommandType type,
        double targetTemperature = 0.0
        );

    QNetworkAccessManager m_networkManager;
    QUrl m_baseUrl;
    DeviceStatus m_status;
    bool m_requestPending = false;
    int m_timeout;
    QTimer m_requestTimer;
    bool m_requestTimedOut = false;
};