#include "FakeEsp32Client.h"

void FakeEsp32Client::requestStatus()
{
    ++m_requestCount;
}

void FakeEsp32Client::simulateStatusReceived(const DeviceStatus &status)
{
    emit statusReceived(status);
}

void FakeEsp32Client::simulateCommunicationError(const QString &message)
{
    emit communicationError(message);
}