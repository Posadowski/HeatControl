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

    int requestCount() const {
        return m_requestCount;
    }
    void simulateStatusReceived(const DeviceStatus &status);
    void simulateCommunicationError(const QString &message);
private:
    int m_requestCount = 0;
};