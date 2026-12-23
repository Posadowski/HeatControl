#include "tst_appcontroller.h"
#include <QCoreApplication>
#include <QtTest>
#include <QSignalSpy>

#include "FakeEsp32Client.h"
#include "src/app/AppController.h"

void AppControllerTest::startMonitoring()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy monitoringSpy(
        &controller,
        &AppController::monitoringChanged
        );

    QVERIFY(monitoringSpy.isValid());

    controller.startMonitoring();

    QVERIFY(controller.isMonitoring());
    QCOMPARE(fakeClient.requestCount(), 1);
    QCOMPARE(monitoringSpy.count(), 1);
}

void AppControllerTest::stopMonitoring()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy monitoringSpy(
        &controller,
        &AppController::monitoringChanged
        );

    QVERIFY(monitoringSpy.isValid());

    controller.startMonitoring();
    controller.stopMonitoring();

    QVERIFY(!controller.isMonitoring());
    QCOMPARE(monitoringSpy.count(), 2);
    QCOMPARE(fakeClient.requestCount(), 1);
}

void AppControllerTest::startMonitoringTwice()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy monitoringSpy(
        &controller,
        &AppController::monitoringChanged
        );

    controller.startMonitoring();
    controller.startMonitoring();

    QVERIFY(controller.isMonitoring());
    QCOMPARE(fakeClient.requestCount(), 1);
    QCOMPARE(monitoringSpy.count(), 1);
}

void AppControllerTest::receivesStatus()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy temperatureSpy(
        &controller,
        &AppController::temperatureChanged
        );

    QVERIFY(temperatureSpy.isValid());

    DeviceStatus status;
    status.temperature = 25.5;
    status.target_temperature = 80.0;
    status.heater_enabled = true;
    status.sensor_ok = true;

    fakeClient.simulateStatusReceived(status);

    QCOMPARE(controller.readTemperature(), 25.5);
    QCOMPARE(temperatureSpy.count(), 1);
}

void AppControllerTest::ignoresSmallTemperatureChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.50;
    firstStatus.target_temperature = 80.0;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy temperatureSpy(
        &controller,
        &AppController::temperatureChanged
        );

    QVERIFY(temperatureSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.temperature = 25.505;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.readTemperature(), 25.505);
    QCOMPARE(temperatureSpy.count(), 0);
}

void AppControllerTest::detectsSignificantTemperatureChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.50;
    firstStatus.target_temperature = 80.0;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy temperatureSpy(
        &controller,
        &AppController::temperatureChanged
        );

    QVERIFY(temperatureSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.temperature = 25.52;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.readTemperature(), 25.52);
    QCOMPARE(temperatureSpy.count(), 1);
}

void AppControllerTest::temperatureChangeAtToleranceBoundary()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.50;
    firstStatus.target_temperature = 80.0;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy temperatureSpy(
        &controller,
        &AppController::temperatureChanged
        );

    QVERIFY(temperatureSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.temperature = 25.51;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.readTemperature(), 25.51);
    QCOMPARE(temperatureSpy.count(), 0);
}

void AppControllerTest::detectsTargetTemperatureChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.50;
    firstStatus.target_temperature = 80.0;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy temperatureSpy(
        &controller,
        &AppController::targetTemperatureChanged
        );

    QVERIFY(temperatureSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.target_temperature = 85.0;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.readTargetTemperature(), 85.0);
    QCOMPARE(temperatureSpy.count(), 1);
}

void AppControllerTest::detectsHeaterStateChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.heater_enabled = false;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy heaterSpy(
        &controller,
        &AppController::heaterStateChanged
        );

    QVERIFY(heaterSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.heater_enabled = true;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.isHeaterEnabled(), true);
    QCOMPARE(heaterSpy.count(), 1);
}

void AppControllerTest::detectsSensorStateChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    DeviceStatus firstStatus;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);

    QSignalSpy sensorSpy(
        &controller,
        &AppController::sensorStateChanged
        );

    QVERIFY(sensorSpy.isValid());

    DeviceStatus secondStatus = firstStatus;
    secondStatus.sensor_ok = false;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.isSensorOk(), false);
    QCOMPARE(sensorSpy.count(), 1);
}

void AppControllerTest::detectsValidTemperature()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy temperatureValiditySpy(
        &controller,
        &AppController::temperatureValidityChanged
        );
    QVERIFY(temperatureValiditySpy.isValid());
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.isTemperatureValid(),true);
    QCOMPARE(temperatureValiditySpy.count(), 1);
}

void AppControllerTest::detectsInvalidTemperatureAfterSensorFailure()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy temperatureValiditySpy(
        &controller,
        &AppController::temperatureValidityChanged
        );
    QVERIFY(temperatureValiditySpy.isValid());

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.isTemperatureValid(),true);


    DeviceStatus secondStatus = firstStatus;
    secondStatus.sensor_ok = false;

    fakeClient.simulateStatusReceived(secondStatus);

    QCOMPARE(controller.isTemperatureValid(),false);
    QCOMPARE(temperatureValiditySpy.count(), 2);
}

void AppControllerTest::detectsStatusAvailability()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy statusAvailabilitySpy(
        &controller,
        &AppController::statusAvailableChanged
        );
    QVERIFY(statusAvailabilitySpy.isValid());
    QCOMPARE(controller.hasValidStatus(),false);
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.hasValidStatus(),true);
    QCOMPARE(statusAvailabilitySpy.count(), 1);
}

void AppControllerTest::doesNotEmitStatusAvailableChangedAgain()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy statusAvailabilitySpy(
        &controller,
        &AppController::statusAvailableChanged
        );
    QVERIFY(statusAvailabilitySpy.isValid());
    QCOMPARE(controller.hasValidStatus(),false);
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.hasValidStatus(),true);
    QCOMPARE(statusAvailabilitySpy.count(), 1);

    DeviceStatus secondStatus = firstStatus;
    secondStatus.temperature = 25.50;
    fakeClient.simulateStatusReceived(secondStatus);
    QCOMPARE(controller.hasValidStatus(),true);
    QCOMPARE(statusAvailabilitySpy.count(), 1);
}

void AppControllerTest::changesPollInterval()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QCOMPARE(controller.pollInterval(),5000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
}

void AppControllerTest::doesNotChangePollIntervalWhenValueIsTheSame()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QCOMPARE(controller.pollInterval(),5000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
}

void AppControllerTest::rejectsInvalidPollInterval()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QCOMPARE(controller.pollInterval(),5000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
    controller.setPollInterval(0);
    QCOMPARE(controller.pollInterval(),1000);
    controller.setPollInterval(-100);
    QCOMPARE(controller.pollInterval(),1000);
}

void AppControllerTest::emitsPollIntervalChangedWhenValueChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy pollIntervalSpy(
        &controller,
        &AppController::pollIntervalChanged
        );
    QVERIFY(pollIntervalSpy.isValid());

    QCOMPARE(controller.pollInterval(),5000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
    QCOMPARE(pollIntervalSpy.count(), 1);
    controller.setPollInterval(2000);
    QCOMPARE(controller.pollInterval(),2000);
    QCOMPARE(pollIntervalSpy.count(), 2);
}

void AppControllerTest::doesNotEmitPollIntervalChangedForInvalidValues()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy pollIntervalSpy(
        &controller,
        &AppController::pollIntervalChanged
        );
    QVERIFY(pollIntervalSpy.isValid());

    QCOMPARE(controller.pollInterval(),5000);
    controller.setPollInterval(1000);
    QCOMPARE(controller.pollInterval(),1000);
    QCOMPARE(pollIntervalSpy.count(), 1);
    controller.setPollInterval(0);
    QCOMPARE(controller.pollInterval(),1000);
    QCOMPARE(pollIntervalSpy.count(), 1);
    controller.setPollInterval(-100);
    QCOMPARE(controller.pollInterval(),1000);
    QCOMPARE(pollIntervalSpy.count(), 1);
}

void AppControllerTest::emitsStatusTimeoutChangedWhenValueChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy statusTimeoutSpy(
        &controller,
        &AppController::statusTimeoutChanged
        );
    QVERIFY(statusTimeoutSpy.isValid());

    QCOMPARE(controller.statusTimeout(),15000);
    controller.setStatusTimeout(10000);
    QCOMPARE(controller.statusTimeout(),10000);
    QCOMPARE(statusTimeoutSpy.count(), 1);
    controller.setStatusTimeout(20000);
    QCOMPARE(controller.statusTimeout(),20000);
    QCOMPARE(statusTimeoutSpy.count(), 2);
}

void AppControllerTest::doesNotEmitStatusTimeoutChangedForInvalidValues()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);

    QSignalSpy statusTimeoutSpy(
        &controller,
        &AppController::statusTimeoutChanged
        );
    QVERIFY(statusTimeoutSpy.isValid());

    QCOMPARE(controller.statusTimeout(),15000);
    controller.setStatusTimeout(10000);
    QCOMPARE(controller.statusTimeout(),10000);
    QCOMPARE(statusTimeoutSpy.count(), 1);
    controller.setStatusTimeout(10000);
    QCOMPARE(controller.statusTimeout(),10000);
    QCOMPARE(statusTimeoutSpy.count(), 1);
    controller.setStatusTimeout(0);
    QCOMPARE(controller.statusTimeout(),10000);
    QCOMPARE(statusTimeoutSpy.count(), 1);
    controller.setStatusTimeout(-100);
    QCOMPARE(controller.statusTimeout(),10000);
    QCOMPARE(statusTimeoutSpy.count(), 1);
}

void AppControllerTest::detectsStaleStatusAfterTimeout()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy statusStaleSpy(
        &controller,
        &AppController::statusStaleChanged
        );
    QVERIFY(statusStaleSpy.isValid());
    controller.setStatusTimeout(50);
    QCOMPARE(controller.hasValidStatus(),false);
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QTRY_VERIFY(controller.isStatusStale());
    QCOMPARE(controller.hasValidStatus(),true);
    QCOMPARE(statusStaleSpy.count(), 1);
}

void AppControllerTest::clearsStaleStatusAfterReceivingNewStatus()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy statusStaleSpy(
        &controller,
        &AppController::statusStaleChanged
        );
    QVERIFY(statusStaleSpy.isValid());
    controller.setStatusTimeout(50);
    QCOMPARE(controller.hasValidStatus(),false);
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QTRY_VERIFY(controller.isStatusStale());
    QCOMPARE(controller.hasValidStatus(),true);
    QCOMPARE(statusStaleSpy.count(), 1);

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.hasValidStatus(), true);
    QCOMPARE(controller.isStatusStale(), false);
    QCOMPARE(statusStaleSpy.count(), 2);
}

void AppControllerTest::restartsStatusTimeoutAfterReceivingNewStatus()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy statusStaleSpy(
        &controller,
        &AppController::statusStaleChanged
        );
    QVERIFY(statusStaleSpy.isValid());
    controller.setStatusTimeout(100);
    QCOMPARE(controller.hasValidStatus(),false);
    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;

    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.hasValidStatus(),true);

    QTest::qWait(60);
    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.hasValidStatus(), true);
    QCOMPARE(controller.isStatusStale(), false);
    QCOMPARE(statusStaleSpy.count(), 0);
    QTest::qWait(60);
    QCOMPARE(controller.isStatusStale(), false);
    QCOMPARE(statusStaleSpy.count(), 0);
}

void AppControllerTest::receivesCommunicationError()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy communicationErrorSpy(
        &controller,
        &AppController::communicationErrorChanged
        );
    QVERIFY(communicationErrorSpy.isValid());
    QCOMPARE(controller.errorMessage(), QString());
    fakeClient.simulateCommunicationError("Connection refused");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Connection refused"));
    QCOMPARE(communicationErrorSpy.count(), 1);
}

void AppControllerTest::doesNotEmitCommunicationErrorChangedForSameMessage()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy communicationErrorSpy(
        &controller,
        &AppController::communicationErrorChanged
        );
    QVERIFY(communicationErrorSpy.isValid());
    QCOMPARE(controller.errorMessage(), QString());
    fakeClient.simulateCommunicationError("Connection refused");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Connection refused"));
    QCOMPARE(communicationErrorSpy.count(), 1);
    fakeClient.simulateCommunicationError("Connection refused");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Connection refused"));
    QCOMPARE(communicationErrorSpy.count(), 1);
}

void AppControllerTest::clearsCommunicationErrorAfterReceivingStatus()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy communicationErrorSpy(
        &controller,
        &AppController::communicationErrorChanged
        );
    QVERIFY(communicationErrorSpy.isValid());
    QCOMPARE(controller.errorMessage(), QString());
    fakeClient.simulateCommunicationError("Connection refused");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Connection refused"));
    QCOMPARE(communicationErrorSpy.count(), 1);

    DeviceStatus firstStatus;
    firstStatus.temperature = 25.00;
    firstStatus.sensor_ok = true;
    fakeClient.simulateStatusReceived(firstStatus);
    QCOMPARE(controller.errorMessage(), QString());
    QCOMPARE(communicationErrorSpy.count(), 2);
}

void AppControllerTest::updatesCommunicationErrorWhenMessageChanges()
{
    FakeEsp32Client fakeClient;
    AppController controller(&fakeClient);
    QSignalSpy communicationErrorSpy(
        &controller,
        &AppController::communicationErrorChanged
        );
    QVERIFY(communicationErrorSpy.isValid());
    QCOMPARE(controller.errorMessage(), QString());
    fakeClient.simulateCommunicationError("Connection refused");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Connection refused"));
    QCOMPARE(communicationErrorSpy.count(), 1);
    fakeClient.simulateCommunicationError("Host not found");
    QCOMPARE(controller.errorMessage(), QStringLiteral("Host not found"));
    QCOMPARE(communicationErrorSpy.count(), 2);
}

void AppControllerTest::detectsApiVersionChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::apiVersionChanged);

    DeviceStatus status;
    status.api_version = 1;

    client.simulateStatusReceived(status);

    QCOMPARE(controller.apiVersion(), 1);
    QCOMPARE(spy.count(), 1);

    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 1);

    status.api_version = 2;
    client.simulateStatusReceived(status);

    QCOMPARE(controller.apiVersion(), 2);
    QCOMPARE(spy.count(), 2);
}

void AppControllerTest::detectsHeaterPowerChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::heaterPowerChanged);

    DeviceStatus status;
    status.heater_power = 50.0;

    client.simulateStatusReceived(status);

    QCOMPARE(controller.heaterPower(), 50.0);
    QCOMPARE(spy.count(), 1);

    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 1);

    status.heater_power = 75.0;
    client.simulateStatusReceived(status);

    QCOMPARE(controller.heaterPower(), 75.0);
    QCOMPARE(spy.count(), 2);
}

void AppControllerTest::detectsHeaterFaultChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::heaterFaultChanged);

    DeviceStatus status;
    status.heater_fault = "none";

    client.simulateStatusReceived(status);

    QCOMPARE(controller.heaterFault(), QStringLiteral("none"));
    QCOMPARE(spy.count(), 1);

    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 1);

    status.heater_fault = "overtemperature";
    client.simulateStatusReceived(status);

    QCOMPARE(controller.heaterFault(), QStringLiteral("overtemperature"));
    QCOMPARE(spy.count(), 2);
}

void AppControllerTest::passesPrimarySensorId()
{
    FakeEsp32Client client;
    AppController controller(&client);

    DeviceStatus status;
    status.primary_sensor_id = QStringLiteral("sensor_1");

    client.simulateStatusReceived(status);

    QCOMPARE(controller.primarySensorId(),
             QStringLiteral("sensor_1"));

    status.primary_sensor_id = std::nullopt;
    client.simulateStatusReceived(status);

    QVERIFY(controller.primarySensorId().isEmpty());
}

void AppControllerTest::passesSensorList()
{
    FakeEsp32Client client;
    AppController controller(&client);

    DeviceStatus status;

    SensorStatus sensor1;
    sensor1.id = QStringLiteral("sensor_1");
    sensor1.value = 25.5;
    sensor1.age_ms = 100;

    SensorStatus sensor2;
    sensor2.id = QStringLiteral("sensor_2");
    sensor2.value = std::nullopt;
    sensor2.age_ms = 250;

    status.sensors.append(sensor1);
    status.sensors.append(sensor2);

    client.simulateStatusReceived(status);

    const QVariantList sensors = controller.sensors();

    QCOMPARE(sensors.size(), 2);

    const QVariantMap first = sensors[0].toMap();

    QCOMPARE(first.value("id").toString(),
             QStringLiteral("sensor_1"));
    QVERIFY(first.value("value").isValid());
    QCOMPARE(first.value("value").toDouble(), 25.5);
    QCOMPARE(first.value("age_ms").toLongLong(), qint64(100));

    const QVariantMap second = sensors[1].toMap();

    QCOMPARE(second.value("id").toString(),
             QStringLiteral("sensor_2"));
    QVERIFY(!second.value("value").isValid());
    QCOMPARE(second.value("age_ms").toLongLong(), qint64(250));
}

void AppControllerTest::detectsPrimarySensorIdChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::primarySensorChanged);

    DeviceStatus status;
    status.primary_sensor_id = QStringLiteral("sensor_1");

    client.simulateStatusReceived(status);

    QCOMPARE(controller.primarySensorId(), QStringLiteral("sensor_1"));
    QCOMPARE(spy.count(), 1);

    status.primary_sensor_id = QStringLiteral("sensor_2");
    client.simulateStatusReceived(status);

    QCOMPARE(controller.primarySensorId(), QStringLiteral("sensor_2"));
    QCOMPARE(spy.count(), 2);
}

void AppControllerTest::doesNotEmitPrimarySensorChangedForSameId()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::primarySensorChanged);

    DeviceStatus status;
    status.primary_sensor_id = QStringLiteral("sensor_1");

    client.simulateStatusReceived(status);
    QCOMPARE(spy.count(), 1);

    client.simulateStatusReceived(status);
    QCOMPARE(spy.count(), 1);
}

void AppControllerTest::detectsSensorValueChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::sensorsChanged);

    DeviceStatus status;

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor_1");
    sensor.value = 25.0;
    sensor.age_ms = 100;

    status.sensors.append(sensor);

    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 1);

    status.sensors[0].value = 26.5;
    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 2);

    const QVariantMap result = controller.sensors()[0].toMap();
    QCOMPARE(result.value("value").toDouble(), 26.5);
}

void AppControllerTest::detectsSensorAgeChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::sensorsChanged);

    DeviceStatus status;

    SensorStatus sensor;
    sensor.id = QStringLiteral("sensor_1");
    sensor.value = 25.0;
    sensor.age_ms = 100;

    status.sensors.append(sensor);

    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 1);

    status.sensors[0].age_ms = 200;
    client.simulateStatusReceived(status);

    QCOMPARE(spy.count(), 2);

    const QVariantMap result = controller.sensors()[0].toMap();
    QCOMPARE(result.value("age_ms").toLongLong(), qint64(200));
}

void AppControllerTest::detectsSensorCountChanges()
{
    FakeEsp32Client client;
    AppController controller(&client);

    QSignalSpy spy(&controller, &AppController::sensorsChanged);

    DeviceStatus status;

    SensorStatus sensor1;
    sensor1.id = QStringLiteral("sensor_1");
    sensor1.value = 25.0;
    sensor1.age_ms = 100;

    status.sensors.append(sensor1);

    client.simulateStatusReceived(status);

    QCOMPARE(controller.sensors().size(), 1);
    QCOMPARE(spy.count(), 1);

    SensorStatus sensor2;
    sensor2.id = QStringLiteral("sensor_2");
    sensor2.value = 30.0;
    sensor2.age_ms = 150;

    status.sensors.append(sensor2);

    client.simulateStatusReceived(status);

    QCOMPARE(controller.sensors().size(), 2);
    QCOMPARE(spy.count(), 2);
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    AppControllerTest test;
    return QTest::qExec(&test, argc, argv);
}
