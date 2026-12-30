#pragma once

#include <QObject>
#include "DeviceStatus.h"

class IDeviceClient : public QObject
{
    Q_OBJECT

public:
    explicit IDeviceClient(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    virtual ~IDeviceClient() = default;
    virtual void requestStatus() = 0;
    virtual void startHeater() = 0;
    virtual void stopHeater() = 0;
    virtual void setTargetTemperature(double temperature) = 0;

signals:
    void communicationError(const QString &message);
    void statusReceived(DeviceStatus status);
    void commandFinished(bool success, const QString &message);
};