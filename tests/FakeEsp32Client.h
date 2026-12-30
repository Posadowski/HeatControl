
#pragma once

#include "src/network/IDeviceClient.h"

class FakeEsp32Client : public IDeviceClient
{
    Q_OBJECT

public:
    explicit FakeEsp32Client(QObject *parent = nullptr)
        : IDeviceClient(parent)
    {
    }

    void requestStatus() override;
    void startHeater() override;
    void stopHeater() override;
    void setTargetTemperature(double temperature) override;

    int requestCount() const;
    int startHeaterCount() const;
    int stopHeaterCount() const;
    int setTargetTemperatureCount() const;

    double lastTargetTemperature() const;

    void simulateStatusReceived(const DeviceStatus &status);
    void simulateCommunicationError(const QString &message);
    void simulateCommandFinished(
        bool success,
        const QString &message = QString()
        );

private:
    int m_requestCount = 0;
    int m_startHeaterCount = 0;
    int m_stopHeaterCount = 0;
    int m_setTargetTemperatureCount = 0;

    double m_lastTargetTemperature = 0.0;
};
