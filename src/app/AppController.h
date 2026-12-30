
#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

#include "src/network/IDeviceClient.h"
#include "src/network/DeviceStatus.h"

class AppController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(double temperature READ readTemperature NOTIFY temperatureChanged)
    Q_PROPERTY(double targetTemperature READ readTargetTemperature NOTIFY targetTemperatureChanged)
    Q_PROPERTY(bool heaterEnabled READ isHeaterEnabled NOTIFY heaterStateChanged)
    Q_PROPERTY(bool sensorOk READ isSensorOk NOTIFY sensorStateChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY communicationErrorChanged)
    Q_PROPERTY(bool statusAvailable READ hasValidStatus NOTIFY statusAvailableChanged)
    Q_PROPERTY(bool temperatureValid READ isTemperatureValid NOTIFY temperatureValidityChanged)
    Q_PROPERTY(bool statusStale READ isStatusStale NOTIFY statusStaleChanged)
    Q_PROPERTY(bool monitoring READ isMonitoring NOTIFY monitoringChanged)
    Q_PROPERTY(int pollInterval READ pollInterval WRITE setPollInterval NOTIFY pollIntervalChanged)
    Q_PROPERTY(int statusTimeout READ statusTimeout WRITE setStatusTimeout NOTIFY statusTimeoutChanged)
    Q_PROPERTY(int apiVersion READ apiVersion NOTIFY apiVersionChanged)
    Q_PROPERTY(double heaterPower READ heaterPower NOTIFY heaterPowerChanged)
    Q_PROPERTY(QString heaterFault READ heaterFault NOTIFY heaterFaultChanged)
    Q_PROPERTY(QString primarySensorId READ primarySensorId NOTIFY primarySensorChanged)
    Q_PROPERTY(QVariantList sensors READ sensors NOTIFY sensorsChanged)

    Q_PROPERTY(bool commandPending READ commandPending NOTIFY commandPendingChanged)
    Q_PROPERTY(QString commandError READ commandError NOTIFY commandErrorChanged)

public:
    explicit AppController(
        IDeviceClient *deviceClient,
        QObject *parent = nullptr
        );

    Q_INVOKABLE void requestStatus();
    Q_INVOKABLE void startMonitoring();
    Q_INVOKABLE void stopMonitoring();

    Q_INVOKABLE void startHeater();
    Q_INVOKABLE void stopHeater();
    Q_INVOKABLE void setTargetTemperature(double temperature);

    void setPollInterval(int interval);
    int pollInterval() const;

    void setStatusTimeout(int timeout);
    int statusTimeout() const;

    double readTemperature() const;
    double readTargetTemperature() const;

    bool isHeaterEnabled() const;
    bool isSensorOk() const;

    QString errorMessage() const;

    bool hasValidStatus() const;
    bool isTemperatureValid() const;
    bool isStatusStale() const;
    bool isMonitoring() const;

    int apiVersion() const;
    double heaterPower() const;
    QString heaterFault() const;
    QString primarySensorId() const;
    QVariantList sensors() const;

    bool commandPending() const;
    QString commandError() const;

signals:
    void temperatureChanged();
    void targetTemperatureChanged();
    void heaterStateChanged();
    void sensorStateChanged();
    void communicationErrorChanged();
    void statusAvailableChanged();
    void temperatureValidityChanged();
    void statusStaleChanged();
    void monitoringChanged();
    void pollIntervalChanged();
    void statusTimeoutChanged();
    void apiVersionChanged();
    void heaterPowerChanged();
    void heaterFaultChanged();
    void primarySensorChanged();
    void sensorsChanged();

    void commandPendingChanged();
    void commandErrorChanged();

private:
    IDeviceClient *m_deviceClient;
    DeviceStatus m_deviceStatus;

    QString m_errorMessage;
    bool m_hasValidStatus = false;
    bool m_temperatureValid = false;

    QTimer m_statusTimer;
    bool m_statusStale = false;
    int m_statusTimeout = 15000;

    QTimer m_pollTimer;
    int m_pollInterval = 5000;

    bool m_monitoring = false;

    bool m_commandPending = false;
    QString m_commandError;

    void onStatusReceived(DeviceStatus status);
    void onCommunicationError(const QString &message);
    void onCommandFinished(bool success, const QString &message);
    void onStatusTimeout();
};
