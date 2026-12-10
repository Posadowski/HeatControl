#pragma once
#include <QObject>
#include <QString>
#include "src/network/Esp32Client.h"
#include "src/network/DeviceStatus.h"

class AppController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(double temperature READ readTemperature NOTIFY temperatureChanged)
    Q_PROPERTY(double targetTemperature READ readTargetTemperature NOTIFY targetTemperatureChanged)
    Q_PROPERTY(bool heaterEnabled READ isHeaterEnabled NOTIFY heaterStateChanged)
    Q_PROPERTY(bool sensorOk READ isSensorOk NOTIFY sensorStateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY communicationErrorChanged)
public:
    explicit AppController(QObject *parent = nullptr);

    Q_INVOKABLE void requestStatus();
    double readTemperature() const;
    double readTargetTemperature() const;
    bool isHeaterEnabled() const;
    bool isSensorOk() const;
    QString errorMessage() const;
signals:
    void temperatureChanged();
    void targetTemperatureChanged();
    void heaterStateChanged();
    void sensorStateChanged();
    void communicationErrorChanged();
private:
    Esp32Client m_esp32Client;
    struct DeviceStatus m_deviceStatus;
    QString m_errorMessage;

    void onStatusReceived(struct DeviceStatus status);
    void onCommunicationError(const QString &message);
};
