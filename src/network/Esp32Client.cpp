#include "Esp32Client.h"
#include <cmath>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
    constexpr int defaultRequestTimeout = 5000;
}

Esp32Client::Esp32Client(const QUrl &baseUrl, const int timeout, QObject *parent)
    : IDeviceClient(parent),
    m_baseUrl(baseUrl),
    m_timeout(timeout > 0 ? timeout : defaultRequestTimeout)
{
    m_requestTimer.setSingleShot(true);
}

int Esp32Client::timeout() const{
    return m_timeout;
}

void Esp32Client::requestStatus(){
    if(m_requestPending){
        return;
    }
    m_requestPending = true;
    QUrl endpointUrl = m_baseUrl;
    endpointUrl.setPath(QStringLiteral("/api/status"));
    QNetworkRequest request(endpointUrl);
    m_requestTimer.stop();
    m_requestTimedOut = false;
    QNetworkReply *reply = m_networkManager.get(request);
    QObject::connect(&m_requestTimer, &QTimer::timeout,
                     reply, [this, reply]() {
                         m_requestTimedOut = true;
                         reply->abort();
                     });
    QObject::connect(reply, &QNetworkReply::finished, this, [this, reply](){
            m_requestTimer.stop();
            m_requestPending = false;
            if(m_requestTimedOut){
                 emit communicationError("Request timed out");
            } else if (reply->error()) {
                const QVariant statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
                qWarning() << "Response error code: " << statusCode;
                emit communicationError(reply->errorString());
            } else {
                QByteArray responseData = reply->readAll();
                QJsonParseError parseError;
                QJsonDocument doc = QJsonDocument::fromJson(responseData, &parseError);
                if (parseError.error != QJsonParseError::NoError) {
                    qWarning() << "JSON parser error:" << parseError.errorString();
                    emit communicationError(QStringLiteral("JSON parser error: ") + parseError.errorString());
                } else if (!doc.isObject()) {
                    qWarning() << "JSON response is not an object";
                    emit communicationError("JSON response is not an object");
                } else {
                    const QJsonObject rootObj = doc.object();
                    DeviceStatus tmpStatus;
                    bool allFieldsValid  = true;

                    const QJsonValue temperatureValue = rootObj.value(QStringLiteral("temperature"));
                    const QJsonValue targetTemperatureValue = rootObj.value(QStringLiteral("target_temperature"));
                    const QJsonValue heaterEnabledValue = rootObj.value(QStringLiteral("heater_enabled"));
                    const QJsonValue sensorOkValue = rootObj.value(QStringLiteral("sensor_ok"));

                    if(temperatureValue.isDouble()){
                        tmpStatus.temperature = temperatureValue.toDouble();
                        if(std::isfinite(tmpStatus.temperature) == false) {
                            allFieldsValid  = false;
                        }
                    } else {
                        allFieldsValid  = false;
                    }

                    if(targetTemperatureValue.isDouble()){
                        tmpStatus.target_temperature = targetTemperatureValue.toDouble();
                        if(std::isfinite(tmpStatus.target_temperature) == false) {
                            allFieldsValid  = false;
                        }
                    } else {
                        allFieldsValid  = false;
                    }

                    if(heaterEnabledValue.isBool()){
                        tmpStatus.heater_enabled = heaterEnabledValue.toBool();
                    } else {
                        allFieldsValid  = false;
                    }

                    if(sensorOkValue.isBool()){
                        tmpStatus.sensor_ok = sensorOkValue.toBool();
                    } else {
                        allFieldsValid  = false;
                    }
                    if(allFieldsValid  == true) {
                        m_status = tmpStatus;
                        emit statusReceived(m_status);
                    } else {
                        emit communicationError(QStringLiteral("Invalid or missing fields in JSON response"));
                    }
                }
            }
            reply->deleteLater();
        }
    );
    m_requestTimer.start(m_timeout);
}
