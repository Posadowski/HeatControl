#pragma once

#include <QObject>

class Esp32ClientTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void receivesValidStatus();
    void rejectsInvalidFieldType();
    void rejectsMissingField();
    void rejectsMalformedJson();
    void handlesHttpError();
    void ignoresRequestWhilePending();
    void changeTimeoutValue();
    void invalidTimeoutUsesDefault();
    void handlesRequestTimeout();
    void handlesCommandTimeout();
    void acceptsNullTemperature();
    void rejectsUnsupportedApiVersion();
    void rejectsInvalidSensorAge();
    void rejectsInvalidSensorValue();
    void rejectsEmptySensorId();
    void rejectsInvalidHeaterPower();
    void rejectsHeaterPowerAboveMaximum();
    void rejectsUnknownHeaterFault();
    void rejectsEmptyPrimarySensorId();
    void acceptsStatusWithoutSensors();
    void preservesLastValidStatusAfterInvalidResponse();
    void acceptsMaximumHeaterPower();

    void startsHeaterSuccessfully();
    void stopsHeaterSuccessfully();
    void setsTargetTemperatureSuccessfully();

    void rejectsUnexpectedStartResponse();
    void rejectsUnexpectedStopResponse();
    void rejectsUnexpectedTargetResponse();
    void rejectsMalformedCommandResponse();

    void rejectsTargetTemperatureBelowMinimum();
    void rejectsTargetTemperatureAboveMaximum();
    void rejectsNonFiniteTargetTemperature();
};