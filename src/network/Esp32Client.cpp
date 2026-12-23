
#include "Esp32Client.h"

#include <cmath>

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QCoreApplication>

namespace {
constexpr int defaultRequestTimeout = 5000;
constexpr int supportedApiVersion = 1;

bool readNullableDouble(
    const QJsonValue &value,
    std::optional<double> &result
    ) {
    if (value.isNull()) {
        result.reset();
        return true;
    }

    if (!value.isDouble()) {
        return false;
    }

    const double number = value.toDouble();

    if (!std::isfinite(number)) {
        return false;
    }

    result = number;
    return true;
}

bool isValidHeaterFault(const QString &fault)
{
    return fault == QStringLiteral("none") ||
           fault == QStringLiteral("invalid_reading") ||
           fault == QStringLiteral("too_low") ||
           fault == QStringLiteral("overtemperature") ||
           fault == QStringLiteral("sensor_timeout");
}

bool parseSensor(
    const QJsonValue &value,
    SensorStatus &sensor
    ) {
    if (!value.isObject()) {
        return false;
    }

    const QJsonObject object = value.toObject();

    const QJsonValue idValue = object.value(QStringLiteral("id"));
    const QJsonValue sensorValue = object.value(QStringLiteral("value"));
    const QJsonValue ageValue = object.value(QStringLiteral("age_ms"));

    if (!idValue.isString() ||
        idValue.toString().isEmpty() ||
        !ageValue.isDouble()) {
        return false;
    }

    const double age = ageValue.toDouble();

    // The upper bound is exclusive because 2^63 cannot fit in qint64.
    constexpr double maxAgeExclusive = 9223372036854775808.0;

    if (!std::isfinite(age) ||
        age < 0.0 ||
        std::floor(age) != age ||
        age >= maxAgeExclusive) {
        return false;
    }

    sensor.id = idValue.toString();
    sensor.age_ms = static_cast<qint64>(age);

    return readNullableDouble(sensorValue, sensor.value);
}
}

Esp32Client::Esp32Client(
    const QUrl &baseUrl,
    const int timeout,
    QObject *parent
    )
    : IDeviceClient(parent),
    m_baseUrl(baseUrl),
    m_timeout(timeout > 0 ? timeout : defaultRequestTimeout)
{
    m_requestTimer.setSingleShot(true);
}

int Esp32Client::timeout() const
{
    return m_timeout;
}

void Esp32Client::requestStatus()
{
    if (m_requestPending) {
        return;
    }

    m_requestPending = true;

    QUrl endpointUrl = m_baseUrl;
    endpointUrl.setPath(QStringLiteral("/api/status"));

    QNetworkRequest request(endpointUrl);

    m_requestTimer.stop();
    m_requestTimedOut = false;

    QNetworkReply *reply = m_networkManager.get(request);

    QObject::connect(
        &m_requestTimer,
        &QTimer::timeout,
        reply,
        [this, reply]() {
            m_requestTimedOut = true;
            reply->abort();
        }
        );

    QObject::connect(
        reply,
        &QNetworkReply::finished,
        this,
        [this, reply]() {
            m_requestTimer.stop();
            m_requestPending = false;

            if (m_requestTimedOut) {
                emit communicationError(
                    QCoreApplication::translate(
                        "Esp32Client",
                        "Request timed out"
                        )
                    );
            }
            else if (reply->error()) {
                const QVariant statusCode =
                    reply->attribute(
                        QNetworkRequest::HttpStatusCodeAttribute
                        );

                qWarning() << "Response error code:" << statusCode;
                emit communicationError(reply->errorString());
            }
            else {
                const QByteArray responseData = reply->readAll();

                QJsonParseError parseError;

                const QJsonDocument doc =
                    QJsonDocument::fromJson(responseData, &parseError);

                if (parseError.error != QJsonParseError::NoError) {
                    qWarning() << "JSON parser error:"
                               << parseError.errorString();

                    emit communicationError(
                        QStringLiteral("JSON parser error: ") +
                        parseError.errorString()
                        );
                }
                else if (!doc.isObject()) {
                    qWarning() << "JSON response is not an object";

                    emit communicationError(
                        QStringLiteral("JSON response is not an object")
                        );
                }
                else {
                    const QJsonObject rootObj = doc.object();

                    DeviceStatus tmpStatus;
                    bool allFieldsValid = true;

                    // API version
                    const QJsonValue apiVersionValue =
                        rootObj.value(QStringLiteral("api_version"));

                    if (!apiVersionValue.isDouble()) {
                        allFieldsValid = false;
                    }
                    else {
                        const double version = apiVersionValue.toDouble();

                        if (!std::isfinite(version) ||
                            std::floor(version) != version ||
                            version != supportedApiVersion) {
                            allFieldsValid = false;
                        }
                        else {
                            tmpStatus.api_version =
                                static_cast<int>(version);
                        }
                    }

                    // Temperature can be null.
                    const QJsonValue temperatureValue =
                        rootObj.value(QStringLiteral("temperature"));

                    if (!readNullableDouble(
                            temperatureValue,
                            tmpStatus.temperature)) {
                        allFieldsValid = false;
                    }

                    // Target temperature
                    const QJsonValue targetTemperatureValue =
                        rootObj.value(
                            QStringLiteral("target_temperature")
                            );

                    if (targetTemperatureValue.isDouble()) {
                        tmpStatus.target_temperature =
                            targetTemperatureValue.toDouble();

                        if (!std::isfinite(
                                tmpStatus.target_temperature)) {
                            allFieldsValid = false;
                        }
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Heater state
                    const QJsonValue heaterEnabledValue =
                        rootObj.value(QStringLiteral("heater_enabled"));

                    if (heaterEnabledValue.isBool()) {
                        tmpStatus.heater_enabled =
                            heaterEnabledValue.toBool();
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Sensor state
                    const QJsonValue sensorOkValue =
                        rootObj.value(QStringLiteral("sensor_ok"));

                    if (sensorOkValue.isBool()) {
                        tmpStatus.sensor_ok = sensorOkValue.toBool();
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Heater power
                    const QJsonValue heaterPowerValue =
                        rootObj.value(QStringLiteral("heater_power"));

                    if (heaterPowerValue.isDouble()) {
                        tmpStatus.heater_power =
                            heaterPowerValue.toDouble();

                        if (!std::isfinite(tmpStatus.heater_power) ||
                            tmpStatus.heater_power < 0.0 ||
                            tmpStatus.heater_power > 100.0) {
                            allFieldsValid = false;
                        }
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Heater fault
                    const QJsonValue heaterFaultValue =
                        rootObj.value(QStringLiteral("heater_fault"));

                    if (heaterFaultValue.isString()) {
                        tmpStatus.heater_fault =
                            heaterFaultValue.toString();

                        if (!isValidHeaterFault(
                                tmpStatus.heater_fault)) {
                            allFieldsValid = false;
                        }
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Primary sensor ID can be null.
                    const QJsonValue primarySensorIdValue =
                        rootObj.value(
                            QStringLiteral("primary_sensor_id")
                            );

                    if (primarySensorIdValue.isNull()) {
                        tmpStatus.primary_sensor_id.reset();
                    }
                    else if (primarySensorIdValue.isString() &&
                             !primarySensorIdValue.toString().isEmpty()) {
                        tmpStatus.primary_sensor_id =
                            primarySensorIdValue.toString();
                    }
                    else {
                        allFieldsValid = false;
                    }

                    // Sensor readings
                    const QJsonValue sensorsValue =
                        rootObj.value(QStringLiteral("sensors"));

                    if (sensorsValue.isArray()) {
                        const QJsonArray sensorsArray =
                            sensorsValue.toArray();

                        for (const QJsonValue &sensorValue :
                             sensorsArray) {
                            SensorStatus sensor;

                            if (!parseSensor(sensorValue, sensor)) {
                                allFieldsValid = false;
                                break;
                            }

                            tmpStatus.sensors.append(sensor);
                        }
                    }
                    else {
                        allFieldsValid = false;
                    }

                    if (allFieldsValid) {
                        m_status = tmpStatus;
                        emit statusReceived(m_status);
                    }
                    else {
                        emit communicationError(
                            QCoreApplication::translate(
                                "Esp32Client",
                                "Invalid or missing fields in JSON response"
                                )
                            );
                    }
                }
            }

            reply->deleteLater();
        }
        );

    m_requestTimer.start(m_timeout);
}
