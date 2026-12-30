
#include "src/app/AppController.h"

#include <QObject>
#include <cmath>

constexpr double tolerance = 0.01;
constexpr double comparisonEpsilon = 1e-9;

namespace {

bool sensorListsEqual(
    const QVector<SensorStatus> &first,
    const QVector<SensorStatus> &second)
{
    if (first.size() != second.size()) {
        return false;
    }

    for (qsizetype i = 0; i < first.size(); ++i) {
        const SensorStatus &a = first[i];
        const SensorStatus &b = second[i];

        if (a.id != b.id ||
            a.value != b.value ||
            a.age_ms != b.age_ms) {
            return false;
        }
    }

    return true;
}

}

AppController::AppController(
    IDeviceClient *deviceClient,
    QObject *parent)
    : QObject(parent),
    m_deviceClient(deviceClient)
{
    if (!m_deviceClient) {
        qFatal("AppController requires a valid IDeviceClient instance");
    }

    connect(
        m_deviceClient,
        &IDeviceClient::statusReceived,
        this,
        &AppController::onStatusReceived
        );

    connect(
        m_deviceClient,
        &IDeviceClient::communicationError,
        this,
        &AppController::onCommunicationError
        );

    connect(
        m_deviceClient,
        &IDeviceClient::commandFinished,
        this,
        &AppController::onCommandFinished
        );

    connect(
        &m_statusTimer,
        &QTimer::timeout,
        this,
        &AppController::onStatusTimeout
        );

    m_statusTimer.setInterval(m_statusTimeout);
    m_statusTimer.setSingleShot(true);

    connect(
        &m_pollTimer,
        &QTimer::timeout,
        this,
        &AppController::requestStatus
        );

    m_pollTimer.setInterval(m_pollInterval);
}

void AppController::requestStatus()
{
    m_deviceClient->requestStatus();
}

void AppController::startMonitoring()
{
    if (!m_monitoring) {
        m_monitoring = true;
        emit monitoringChanged();

        requestStatus();
        m_pollTimer.start();
    }
}

void AppController::stopMonitoring()
{
    if (m_monitoring) {
        m_pollTimer.stop();
        m_monitoring = false;
        emit monitoringChanged();
    }
}

void AppController::startHeater()
{
    if (m_commandPending) {
        return;
    }

    if (!m_hasValidStatus ||
        m_statusStale ||
        !m_deviceStatus.sensor_ok ||
        !m_temperatureValid) {
        return;
    }

    if (!m_commandError.isEmpty()) {
        m_commandError.clear();
        emit commandErrorChanged();
    }

    m_commandPending = true;
    emit commandPendingChanged();

    m_deviceClient->startHeater();
}

void AppController::stopHeater()
{
    if (m_commandPending) {
        return;
    }

    if (!m_commandError.isEmpty()) {
        m_commandError.clear();
        emit commandErrorChanged();
    }

    m_commandPending = true;
    emit commandPendingChanged();

    m_deviceClient->stopHeater();
}

void AppController::setTargetTemperature(double temperature)
{
    if (m_commandPending) {
        return;
    }

    if (!m_commandError.isEmpty()) {
        m_commandError.clear();
        emit commandErrorChanged();
    }

    m_commandPending = true;
    emit commandPendingChanged();

    m_deviceClient->setTargetTemperature(temperature);
}

void AppController::onCommandFinished(
    bool success,
    const QString &message)
{
    if (m_commandPending) {
        m_commandPending = false;
        emit commandPendingChanged();
    }

    const QString newError = success ? QString{} : message;

    if (m_commandError != newError) {
        m_commandError = newError;
        emit commandErrorChanged();
    }

    if (success) {
        requestStatus();
    }
}

bool AppController::commandPending() const
{
    return m_commandPending;
}

QString AppController::commandError() const
{
    return m_commandError;
}

void AppController::setPollInterval(int interval)
{
    if (interval <= 0) {
        return;
    }

    if (interval != m_pollInterval) {
        m_pollInterval = interval;
        m_pollTimer.setInterval(m_pollInterval);
        emit pollIntervalChanged();
    }
}

int AppController::pollInterval() const
{
    return m_pollInterval;
}

void AppController::setStatusTimeout(int timeout)
{
    if (timeout <= 0) {
        return;
    }

    if (timeout != m_statusTimeout) {
        m_statusTimeout = timeout;
        m_statusTimer.setInterval(m_statusTimeout);
        emit statusTimeoutChanged();
    }
}

int AppController::statusTimeout() const
{
    return m_statusTimeout;
}

double AppController::readTemperature() const
{
    return m_deviceStatus.temperature.value_or(0.0);
}

double AppController::readTargetTemperature() const
{
    return m_deviceStatus.target_temperature;
}

bool AppController::isHeaterEnabled() const
{
    return m_deviceStatus.heater_enabled;
}

bool AppController::isSensorOk() const
{
    return m_deviceStatus.sensor_ok;
}

QString AppController::errorMessage() const
{
    return m_errorMessage;
}

bool AppController::hasValidStatus() const
{
    return m_hasValidStatus;
}

bool AppController::isTemperatureValid() const
{
    return m_temperatureValid;
}

bool AppController::isStatusStale() const
{
    return m_statusStale;
}

bool AppController::isMonitoring() const
{
    return m_monitoring;
}

int AppController::apiVersion() const
{
    return m_deviceStatus.api_version;
}

double AppController::heaterPower() const
{
    return m_deviceStatus.heater_power;
}

QString AppController::heaterFault() const
{
    return m_deviceStatus.heater_fault;
}

QString AppController::primarySensorId() const
{
    return m_deviceStatus.primary_sensor_id.value_or(QString{});
}

QVariantList AppController::sensors() const
{
    QVariantList result;

    for (const SensorStatus &sensor : m_deviceStatus.sensors) {
        QVariantMap item;

        item.insert("id", sensor.id);
        item.insert(
            "value",
            sensor.value.has_value()
                ? QVariant(*sensor.value)
                : QVariant{}
            );
        item.insert("age_ms", sensor.age_ms);

        result.append(item);
    }

    return result;
}

void AppController::onStatusTimeout()
{
    if (!m_statusStale) {
        m_statusStale = true;
        emit statusStaleChanged();
    }
}

void AppController::onStatusReceived(DeviceStatus status)
{
    const bool temperatureChangedFlag =
        m_deviceStatus.temperature != status.temperature &&
        (
            !m_deviceStatus.temperature.has_value() ||
            !status.temperature.has_value() ||
            std::abs(
                *m_deviceStatus.temperature - *status.temperature
                ) > tolerance + comparisonEpsilon
            );

    const bool targetTemperatureChangedFlag =
        std::abs(
            m_deviceStatus.target_temperature - status.target_temperature
            ) > tolerance + comparisonEpsilon;

    const bool sensorOkChangedFlag =
        status.sensor_ok != m_deviceStatus.sensor_ok;

    const bool heaterEnabledChangedFlag =
        status.heater_enabled != m_deviceStatus.heater_enabled;

    const bool temperatureInRange =
        status.temperature.has_value() &&
        std::isfinite(*status.temperature) &&
        *status.temperature >= -55.0 &&
        *status.temperature <= 125.0;

    const bool newTemperatureValid =
        temperatureInRange && status.sensor_ok;

    const bool temperatureValidityChangedFlag =
        m_temperatureValid != newTemperatureValid;

    const bool apiVersionChangedFlag =
        m_deviceStatus.api_version != status.api_version;

    const bool heaterPowerChangedFlag =
        std::abs(
            m_deviceStatus.heater_power - status.heater_power
            ) > comparisonEpsilon;

    const bool heaterFaultChangedFlag =
        m_deviceStatus.heater_fault != status.heater_fault;

    const bool primarySensorChangedFlag =
        m_deviceStatus.primary_sensor_id != status.primary_sensor_id;

    const bool sensorsChangedFlag =
        !sensorListsEqual(m_deviceStatus.sensors, status.sensors);

    m_deviceStatus = status;
    m_temperatureValid = newTemperatureValid;

    if (primarySensorChangedFlag) {
        emit primarySensorChanged();
    }

    if (sensorsChangedFlag) {
        emit sensorsChanged();
    }

    if (apiVersionChangedFlag) {
        emit apiVersionChanged();
    }

    if (heaterPowerChangedFlag) {
        emit heaterPowerChanged();
    }

    if (heaterFaultChangedFlag) {
        emit heaterFaultChanged();
    }

    if (temperatureChangedFlag) {
        emit temperatureChanged();
    }

    if (targetTemperatureChangedFlag) {
        emit targetTemperatureChanged();
    }

    if (sensorOkChangedFlag) {
        emit sensorStateChanged();
    }

    if (heaterEnabledChangedFlag) {
        emit heaterStateChanged();
    }

    if (temperatureValidityChangedFlag) {
        emit temperatureValidityChanged();
    }

    if (!m_hasValidStatus) {
        m_hasValidStatus = true;
        emit statusAvailableChanged();
    }

    if (m_statusStale) {
        m_statusStale = false;
        emit statusStaleChanged();
    }

    if (!m_errorMessage.isEmpty()) {
        m_errorMessage.clear();
        emit communicationErrorChanged();
    }

    m_statusTimer.start();
}

void AppController::onCommunicationError(const QString &message)
{
    if (message != m_errorMessage) {
        m_errorMessage = message;
        emit communicationErrorChanged();
    }
}
