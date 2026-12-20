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

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    AppControllerTest test;
    return QTest::qExec(&test, argc, argv);
}
