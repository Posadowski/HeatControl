
#include "QuickTestSetup.h"

#include <QQmlContext>
#include <QQmlEngine>

QuickTestSetup::QuickTestSetup(QObject *parent)
    : QObject(parent)
{
    reset();
}

void QuickTestSetup::reset()
{
    m_appController.reset();
    m_deviceClient.reset();

    m_deviceClient = std::make_unique<FakeEsp32Client>();
    m_appController = std::make_unique<AppController>(
        m_deviceClient.get()
        );
    if (m_engine) {
        m_engine->rootContext()->setContextProperty(
            "appController",
            m_appController.get()
            );
    }
}

void QuickTestSetup::qmlEngineAvailable(QQmlEngine *engine)
{
    m_engine = engine;

    m_engine->rootContext()->setContextProperty(
        "appController",
        m_appController.get()
        );

    m_engine->rootContext()->setContextProperty(
        "testSetup",
        this
        );
}

void QuickTestSetup::simulateNormalStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 42.5;
    status.target_temperature = 65.0;
    status.heater_enabled = true;
    status.sensor_ok = true;
    status.heater_power = 0.75;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = 42.5;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

int QuickTestSetup::requestCount() const
{
    return m_deviceClient->requestCount();
}

int QuickTestSetup::setTargetTemperatureCount() const
{
    return m_deviceClient->setTargetTemperatureCount();
}

double QuickTestSetup::lastTargetTemperature() const
{
    return m_deviceClient->lastTargetTemperature();
}

void QuickTestSetup::simulateHeaterOffStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 42.5;
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = 42.5;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

int QuickTestSetup::startHeaterCount() const
{
    return m_deviceClient->startHeaterCount();
}

int QuickTestSetup::stopHeaterCount() const
{
    return m_deviceClient->stopHeaterCount();
}

void QuickTestSetup::simulateCommandFinished(
    bool success,
    const QString &message
    )
{
    m_deviceClient->simulateCommandFinished(success, message);
}

void QuickTestSetup::setStatusTimeout(int timeout)
{
    m_appController->setStatusTimeout(timeout);
}

void QuickTestSetup::simulateCommunicationError(const QString &message)
{
    m_deviceClient->simulateCommunicationError(message);
}

void QuickTestSetup::simulateSensorErrorStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 42.5;
    status.target_temperature = 65.0;
    status.heater_enabled = true;
    status.sensor_ok = false;
    status.heater_power = 0.75;
    status.primary_sensor_id = "sensor-1";

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateSensorErrorHeaterOffStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 42.5;
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = false;
    status.heater_power = 0.0;
    status.primary_sensor_id = "sensor-1";

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateInvalidTemperatureStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 130.0;
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = 130.0;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateInvalidTemperatureHeaterOnStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 130.0;
    status.target_temperature = 65.0;
    status.heater_enabled = true;
    status.sensor_ok = true;
    status.heater_power = 0.75;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = 130.0;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateNaNTemperatureStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = std::numeric_limits<double>::quiet_NaN();
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = std::numeric_limits<double>::quiet_NaN();
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateInfiniteTemperatureStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = std::numeric_limits<double>::infinity();
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = std::numeric_limits<double>::infinity();
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateMinimumValidTemperatureStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = -55.0;
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = -55.0;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}

void QuickTestSetup::simulateMaximumValidTemperatureStatus()
{
    DeviceStatus status;

    status.api_version = 1;
    status.temperature = 125.0;
    status.target_temperature = 65.0;
    status.heater_enabled = false;
    status.sensor_ok = true;
    status.heater_power = 0.0;
    status.primary_sensor_id = QStringLiteral("sensor-1");

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor-1");
    sensor.value = 125.0;
    sensor.age_ms = 120;

    status.sensors.append(sensor);

    m_deviceClient->simulateStatusReceived(status);
}
