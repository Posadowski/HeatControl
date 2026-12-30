
#include "FakeEsp32Client.h"

void FakeEsp32Client::requestStatus()
{
    ++m_requestCount;
}

void FakeEsp32Client::startHeater()
{
    ++m_startHeaterCount;
}

void FakeEsp32Client::stopHeater()
{
    ++m_stopHeaterCount;
}

void FakeEsp32Client::setTargetTemperature(double temperature)
{
    ++m_setTargetTemperatureCount;
    m_lastTargetTemperature = temperature;
}

int FakeEsp32Client::requestCount() const
{
    return m_requestCount;
}

int FakeEsp32Client::startHeaterCount() const
{
    return m_startHeaterCount;
}

int FakeEsp32Client::stopHeaterCount() const
{
    return m_stopHeaterCount;
}

int FakeEsp32Client::setTargetTemperatureCount() const
{
    return m_setTargetTemperatureCount;
}

double FakeEsp32Client::lastTargetTemperature() const
{
    return m_lastTargetTemperature;
}

void FakeEsp32Client::simulateStatusReceived(
    const DeviceStatus &status)
{
    emit statusReceived(status);
}

void FakeEsp32Client::simulateCommunicationError(
    const QString &message)
{
    emit communicationError(message);
}

void FakeEsp32Client::simulateCommandFinished(
    bool success,
    const QString &message)
{
    emit commandFinished(success, message);
}
