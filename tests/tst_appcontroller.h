#pragma once

#include <QObject>

class AppControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void startMonitoring();
    void stopMonitoring();
    void startMonitoringTwice();
    void receivesStatus();
    void ignoresSmallTemperatureChanges();
    void detectsSignificantTemperatureChanges();
    void temperatureChangeAtToleranceBoundary();
    void detectsTargetTemperatureChanges();
    void detectsHeaterStateChanges();
    void detectsSensorStateChanges();
    void detectsValidTemperature();
    void detectsInvalidTemperatureAfterSensorFailure();
    void detectsStatusAvailability();
    void doesNotEmitStatusAvailableChangedAgain();
    void changesPollInterval();
    void doesNotChangePollIntervalWhenValueIsTheSame();
    void rejectsInvalidPollInterval();
    void emitsPollIntervalChangedWhenValueChanges();
    void doesNotEmitPollIntervalChangedForInvalidValues();
    void emitsStatusTimeoutChangedWhenValueChanges();
    void doesNotEmitStatusTimeoutChangedForInvalidValues();
    void detectsStaleStatusAfterTimeout();
    void clearsStaleStatusAfterReceivingNewStatus();
    void restartsStatusTimeoutAfterReceivingNewStatus();
    void receivesCommunicationError();
    void doesNotEmitCommunicationErrorChangedForSameMessage();
    void clearsCommunicationErrorAfterReceivingStatus();
    void updatesCommunicationErrorWhenMessageChanges();
    void detectsApiVersionChanges();
    void detectsHeaterPowerChanges();
    void detectsHeaterFaultChanges();
    void passesPrimarySensorId();
    void passesSensorList();
    void detectsPrimarySensorIdChanges();
    void doesNotEmitPrimarySensorChangedForSameId();
    void detectsSensorValueChanges();
    void detectsSensorAgeChanges();
    void detectsSensorCountChanges();
    void startsHeater();
    void stopsHeater();
    void setsTargetTemperature();
    void doesNotSendCommandWhileAnotherIsPending();
    void handlesCommandFailure();
    void clearsCommandErrorWhenStartingNewCommand();
    void requestsStatusAfterSuccessfulCommand();
    void doesNotStartHeaterWithoutValidStatus();
    void doesNotStartHeaterWhenSensorIsNotOk();
    void doesNotStartHeaterWhenTemperatureIsInvalid();
    void doesNotStartHeaterWhenStatusIsStale();
    void allowsStoppingHeaterWhenSensorIsNotOk();
};
