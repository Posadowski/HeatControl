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

signals:
    void communicationError(const QString &message);
    void statusReceived(DeviceStatus status);
};