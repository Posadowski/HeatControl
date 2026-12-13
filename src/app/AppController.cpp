#include "src/app/AppController.h"
#include <QObject>
#include <cmath>

constexpr double tolerance = 0.01;
constexpr double comparisonEpsilon = 1e-9;

AppController::AppController(IDeviceClient *deviceClient,QObject *parent) : QObject(parent), m_deviceClient(deviceClient){
    Q_ASSERT(m_deviceClient != nullptr);
    connect(m_deviceClient, &IDeviceClient::statusReceived,
            this, &AppController::onStatusReceived);
    connect(m_deviceClient, &IDeviceClient::communicationError,
            this, &AppController::onCommunicationError);
    connect(&m_statusTimer, &QTimer::timeout,
            this, &AppController::onStatusTimeout);
    m_statusTimer.setInterval(m_statusTimeout);
    m_statusTimer.setSingleShot(true);

    connect(&m_pollTimer, &QTimer::timeout,
            this, &AppController::requestStatus);
    m_pollTimer.setInterval(m_pollInterval);
}

void AppController::requestStatus(){
    m_deviceClient->requestStatus();
}

void AppController::startMonitoring(){
    if(!m_monitoring){
        m_monitoring = true;
        emit monitoringChanged();
        requestStatus();
        m_pollTimer.start();
    }
}

void AppController::stopMonitoring(){
    if(m_monitoring){
        m_pollTimer.stop();
        m_monitoring = false;
        emit monitoringChanged();
    }
}

void AppController::setPollInterval(int interval){
    if (interval <= 0)
        return;
    if(interval != m_pollInterval){
        m_pollInterval = interval;
        m_pollTimer.setInterval(m_pollInterval);
        emit pollIntervalChanged();
    }
}

int AppController::pollInterval() const{
    return m_pollInterval;
}

void AppController::setStatusTimeout(int timeout){
    if (timeout <= 0)
        return;
    if(timeout != m_statusTimeout){
        m_statusTimeout = timeout;
        m_statusTimer.setInterval(m_statusTimeout);
        emit statusTimeoutChanged();
    }
}

int AppController::statusTimeout() const{
    return m_statusTimeout;
}

bool AppController::isMonitoring() const{
    return m_monitoring;
}

double AppController::readTemperature() const{
    return m_deviceStatus.temperature;
}
double AppController::readTargetTemperature() const{
    return m_deviceStatus.target_temperature;
}
bool AppController::isHeaterEnabled() const{
    return m_deviceStatus.heater_enabled;
}
bool AppController::isSensorOk() const{
    return m_deviceStatus.sensor_ok;
}
QString AppController::errorMessage() const{
    return m_errorMessage;
}

bool AppController::hasValidStatus() const{
    return m_hasValidStatus;
}

bool AppController::isTemperatureValid() const{
    return m_temperatureValid;
}

bool AppController::isStatusStale() const{
    return m_statusStale;
}

void AppController::onStatusTimeout(){
    if(!m_statusStale){
        m_statusStale = true;
        emit statusStaleChanged();
    }
}

void AppController::onStatusReceived(DeviceStatus status){
    const bool temperatureChangedFlag =
        std::abs(m_deviceStatus.temperature - status.temperature)
        > tolerance + comparisonEpsilon;
    const bool targetTemperatureChangedFlag =
        std::abs(m_deviceStatus.target_temperature - status.target_temperature)
        > tolerance + comparisonEpsilon;
    const bool sensorOkChangedFlag = (status.sensor_ok != m_deviceStatus.sensor_ok);
    const bool heaterEnabledChangedFlag = (status.heater_enabled != m_deviceStatus.heater_enabled);
    const bool temperatureInRange =
        std::isfinite(status.temperature) &&
        status.temperature >= -55.0 &&
        status.temperature <= 125.0;
    const bool newTemperatureValid = temperatureInRange && status.sensor_ok;
    const bool temperatureValidityChangedFlag = (m_temperatureValid != newTemperatureValid);


    m_deviceStatus = status;
    m_temperatureValid = newTemperatureValid;

    if(temperatureChangedFlag){
        emit temperatureChanged();
    }
    if(targetTemperatureChangedFlag){
       emit targetTemperatureChanged();
    }
    if(sensorOkChangedFlag){
        emit sensorStateChanged();
    }
    if(heaterEnabledChangedFlag){
        emit heaterStateChanged();
    }
    if (!m_errorMessage.isEmpty()) {
        m_errorMessage.clear();
        emit communicationErrorChanged();
    }
    if(temperatureValidityChangedFlag){
        emit temperatureValidityChanged();
    }
    if(!m_hasValidStatus){
        m_hasValidStatus = true;
        emit statusAvailableChanged();
    }
    if(m_statusStale){
        m_statusStale = false;
        emit statusStaleChanged();
    }
    m_statusTimer.start();
}

void AppController::onCommunicationError(const QString &message){

    if(message != m_errorMessage){
        m_errorMessage = message;
        emit communicationErrorChanged();
    }
}
