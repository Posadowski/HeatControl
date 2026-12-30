
#pragma once

#include <memory>
#include <QObject>

#include "src/app/AppController.h"
#include "tests/FakeEsp32Client.h"

class QQmlEngine;

class QuickTestSetup : public QObject
{
    Q_OBJECT

public:
    explicit QuickTestSetup(QObject *parent = nullptr);

    Q_INVOKABLE void reset();
    Q_INVOKABLE void simulateNormalStatus();
    Q_INVOKABLE int requestCount() const;
    Q_INVOKABLE int setTargetTemperatureCount() const;
    Q_INVOKABLE double lastTargetTemperature() const;
    Q_INVOKABLE void simulateHeaterOffStatus();
    Q_INVOKABLE int startHeaterCount() const;
    Q_INVOKABLE int stopHeaterCount() const;
    Q_INVOKABLE void simulateCommandFinished(
        bool success,
        const QString &message = QString()
        );
    Q_INVOKABLE void setStatusTimeout(int timeout);
    Q_INVOKABLE void simulateCommunicationError(const QString &message);
    Q_INVOKABLE void simulateSensorErrorStatus();
    Q_INVOKABLE void simulateSensorErrorHeaterOffStatus();
    Q_INVOKABLE void simulateInvalidTemperatureStatus();
    Q_INVOKABLE void simulateInvalidTemperatureHeaterOnStatus();
    Q_INVOKABLE void simulateNaNTemperatureStatus();
    Q_INVOKABLE void simulateInfiniteTemperatureStatus();
    Q_INVOKABLE void simulateMinimumValidTemperatureStatus();
    Q_INVOKABLE void simulateMaximumValidTemperatureStatus();

public slots:
    void qmlEngineAvailable(QQmlEngine *engine);

private:
    std::unique_ptr<FakeEsp32Client> m_deviceClient;
    std::unique_ptr<AppController> m_appController;
    QQmlEngine *m_engine = nullptr;
};
