#include "tst_esp32client.h"
#include <QtTest/QtTest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>

#include "src/network/Esp32Client.h"

namespace {

QTcpSocket *acceptCommandRequest(
    QTcpServer &server,
    QByteArray &request
    )
{
    QEventLoop loop;
    QTimer timer;

    timer.setSingleShot(true);

    QObject::connect(
        &server,
        &QTcpServer::newConnection,
        &loop,
        &QEventLoop::quit
        );

    QObject::connect(
        &timer,
        &QTimer::timeout,
        &loop,
        &QEventLoop::quit
        );

    if (!server.hasPendingConnections()) {
        timer.start(3000);
        loop.exec();
    }

    if (!server.hasPendingConnections()) {
        return nullptr;
    }

    QTcpSocket *socket = server.nextPendingConnection();

    if (socket == nullptr) {
        return nullptr;
    }

    QObject::connect(
        socket,
        &QTcpSocket::readyRead,
        &loop,
        &QEventLoop::quit
        );

    QObject::connect(
        &timer,
        &QTimer::timeout,
        &loop,
        &QEventLoop::quit
        );

    if (socket->bytesAvailable() == 0) {
        timer.start(3000);
        loop.exec();
    }

    if (socket->bytesAvailable() == 0) {
        socket->deleteLater();
        return nullptr;
    }

    request = socket->readAll();

    return socket;
}

void sendCommandResponse(
    QTcpSocket *socket,
    const QByteArray &body,
    const QByteArray &status = "200 OK"
    )
{
    const QByteArray response =
        "HTTP/1.1 " + status + "\r\n"
                               "Content-Type: application/json\r\n"
                               "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" +
        body;

    socket->write(response);
    socket->flush();
}

} // namespace

void Esp32ClientTest::initTestCase()
{
    qRegisterMetaType<DeviceStatus>("DeviceStatus");
}

void Esp32ClientTest::receivesValidStatus()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );

    QVERIFY(statusSpy.isValid());
    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));
    const QByteArray jsonResponse = R"({
    "api_version": 1,
    "temperature": 25.5,
    "target_temperature": 30.0,
    "heater_enabled": true,
    "sensor_ok": true,
    "heater_power": 50.0,
    "heater_fault": "none",
    "primary_sensor_id": "sensor_1",
    "sensors": [
        {
            "id": "sensor_1",
            "value": 25.5,
            "age_ms": 100
        }
    ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(statusSpy.count(), 1);

    const QList<QVariant> arguments = statusSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const DeviceStatus status = qvariant_cast<DeviceStatus>(arguments.at(0));

    QVERIFY(status.temperature.has_value());
    QCOMPARE(*status.temperature, 25.5);

    QCOMPARE(status.api_version, 1);
    QCOMPARE(status.target_temperature, 30.0);
    QCOMPARE(status.heater_enabled, true);
    QCOMPARE(status.sensor_ok, true);
    QCOMPARE(status.heater_power, 50.0);
    QCOMPARE(status.heater_fault, QStringLiteral("none"));

    QVERIFY(status.primary_sensor_id.has_value());
    QCOMPARE(*status.primary_sensor_id, QStringLiteral("sensor_1"));

    QCOMPARE(status.sensors.size(), 1);
    QCOMPARE(status.sensors[0].id, QStringLiteral("sensor_1"));
    QVERIFY(status.sensors[0].value.has_value());
    QCOMPARE(*status.sensors[0].value, 25.5);
    QCOMPARE(status.sensors[0].age_ms, qint64(100));
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsInvalidFieldType()
{

    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(
        &client,
        &Esp32Client::communicationError
        );

    QVERIFY(errorSpy.isValid());

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));
    const QByteArray jsonResponse = R"({
    "api_version": 1,
    "temperature": "25.5",
    "target_temperature": 30.0,
    "heater_enabled": true,
    "sensor_ok": true,
    "heater_power": 50.0,
    "heater_fault": "none",
    "primary_sensor_id": "sensor_1",
    "sensors": [
        {
            "id": "sensor_1",
            "value": 25.5,
            "age_ms": 100
        }
    ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QList<QVariant> arguments = errorSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const QString errorMessage = arguments.at(0).toString();

    QCOMPARE(
        errorMessage,
        QStringLiteral("Invalid or missing fields in JSON response")
        );
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsMissingField()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(
        &client,
        &Esp32Client::communicationError
        );

    QVERIFY(errorSpy.isValid());

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));
    const QByteArray jsonResponse = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1"
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QList<QVariant> arguments = errorSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const QString errorMessage = arguments.at(0).toString();

    QCOMPARE(
        errorMessage,
        QStringLiteral("Invalid or missing fields in JSON response")
        );
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsMalformedJson()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(
        &client,
        &Esp32Client::communicationError
        );

    QVERIFY(errorSpy.isValid());

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));
    const QByteArray jsonResponse = R"({"temperature": 25.5,)";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QList<QVariant> arguments = errorSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const QString errorMessage = arguments.at(0).toString();

    QVERIFY(
        errorMessage.startsWith(QStringLiteral("JSON parser error:"))
        );
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::handlesHttpError()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(
        &client,
        &Esp32Client::communicationError
        );

    QVERIFY(errorSpy.isValid());

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));

    const QByteArray httpResponse =
        "HTTP/1.1 500 Internal Server Error\r\n"
        "Content-Length: 0\r\n"
        "Connection: close\r\n"
        "\r\n";

    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QList<QVariant> arguments = errorSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const QString errorMessage = arguments.at(0).toString();

    QVERIFY(!errorMessage.isEmpty());
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::ignoresRequestWhilePending()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );

    QVERIFY(statusSpy.isValid());
    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));

    const QByteArray request = socket->readAll();

    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));
    const QByteArray jsonResponse = R"({
    "api_version": 1,
    "temperature": 25.5,
    "target_temperature": 30.0,
    "heater_enabled": true,
    "sensor_ok": true,
    "heater_power": 50.0,
    "heater_fault": "none",
    "primary_sensor_id": "sensor_1",
    "sensors": [
        {
            "id": "sensor_1",
            "value": 25.5,
            "age_ms": 100
        }
    ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    client.requestStatus(); // call request second time
    QVERIFY(!server.waitForNewConnection(100));
    socket->write(httpResponse);
    socket->flush();
    QTRY_COMPARE(statusSpy.count(), 1);
    const QList<QVariant> arguments = statusSpy.takeFirst();

    QCOMPARE(arguments.size(), 1);

    const DeviceStatus status = qvariant_cast<DeviceStatus>(arguments.at(0));

    QVERIFY(status.temperature.has_value());
    QCOMPARE(*status.temperature, 25.5);

    QCOMPARE(status.api_version, 1);
    QCOMPARE(status.target_temperature, 30.0);
    QCOMPARE(status.heater_enabled, true);
    QCOMPARE(status.sensor_ok, true);
    QCOMPARE(status.heater_power, 50.0);
    QCOMPARE(status.heater_fault, QStringLiteral("none"));

    QVERIFY(status.primary_sensor_id.has_value());
    QCOMPARE(*status.primary_sensor_id, QStringLiteral("sensor_1"));

    QCOMPARE(status.sensors.size(), 1);
    QCOMPARE(status.sensors[0].id, QStringLiteral("sensor_1"));
    QVERIFY(status.sensors[0].value.has_value());
    QCOMPARE(*status.sensors[0].value, 25.5);
    QCOMPARE(status.sensors[0].age_ms, qint64(100));
    QCOMPARE(status.sensor_ok, true);
    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::changeTimeoutValue(){
    Esp32Client client;
    QCOMPARE(client.timeout(), 5000);

    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1")
        );
    Esp32Client client1(baseUrl, 1000);
    QCOMPARE(client1.timeout(), 1000);
}
void Esp32ClientTest::invalidTimeoutUsesDefault(){
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1")
        );
    Esp32Client client(baseUrl,0);
    QCOMPARE(client.timeout(), 5000);

    Esp32Client client1(baseUrl,-10);
    QCOMPARE(client1.timeout(), 5000);
}

void Esp32ClientTest::handlesRequestTimeout(){
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl,200);

    QSignalSpy errorSpy(
        &client,
        &Esp32Client::communicationError
        );

    QVERIFY(errorSpy.isValid());

    QSignalSpy statusSpy(
        &client,
        &Esp32Client::statusReceived
        );
    QVERIFY(statusSpy.isValid());

    client.requestStatus();
    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }
    QVERIFY(socket->waitForReadyRead(3000));
    const QByteArray request = socket->readAll();
    QVERIFY(request.contains("GET /api/status"));
    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);
    QCOMPARE(errorSpy.at(0).at(0).toString(),
             QStringLiteral("Request timed out"));
}

void Esp32ClientTest::handlesCommandTimeout()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );

    Esp32Client client(baseUrl, 200);

    QSignalSpy commandSpy(
        &client,
        &Esp32Client::commandFinished
        );

    QVERIFY(commandSpy.isValid());

    client.startHeater();

    QTRY_VERIFY(server.hasPendingConnections());

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket != nullptr);

    QTRY_COMPARE(commandSpy.count(), 1);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QCOMPARE(
        commandSpy.at(0).at(1).toString(),
        QStringLiteral("Request timed out")
        );
}

void Esp32ClientTest::acceptsNullTemperature()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy statusSpy(&client, &Esp32Client::statusReceived);
    QSignalSpy errorSpy(&client, &Esp32Client::communicationError);

    QVERIFY(statusSpy.isValid());
    QVERIFY(errorSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }

    QVERIFY(socket->waitForReadyRead(3000));
    const QByteArray request = socket->readAll();
    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));

    const QByteArray jsonResponse = R"({
        "api_version": 1,
        "temperature": null,
        "target_temperature": 30.0,
        "heater_enabled": false,
        "sensor_ok": false,
        "heater_power": 0.0,
        "heater_fault": "sensor_timeout",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": null,
                "age_ms": 6000
            }
        ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();

    QTRY_COMPARE(statusSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const DeviceStatus status =
        qvariant_cast<DeviceStatus>(statusSpy.takeFirst().at(0));

    QVERIFY(!status.temperature.has_value());
    QVERIFY(!status.sensor_ok);
    QVERIFY(status.sensors.size() == 1);
    QVERIFY(!status.sensors[0].value.has_value());
    QCOMPARE(status.sensors[0].age_ms, qint64(6000));

    socket->disconnectFromHost();
    socket->deleteLater();
}


void Esp32ClientTest::rejectsUnsupportedApiVersion()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(&client, &Esp32Client::communicationError);
    QSignalSpy statusSpy(&client, &Esp32Client::statusReceived);

    QVERIFY(errorSpy.isValid());
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }

    QVERIFY(socket->waitForReadyRead(3000));
    const QByteArray request = socket->readAll();
    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));

    const QByteArray jsonResponse = R"({
        "api_version": 2,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QString errorMessage = errorSpy.takeFirst().at(0).toString();

    QCOMPARE(
        errorMessage,
        QStringLiteral("Invalid or missing fields in JSON response")
        );

    socket->disconnectFromHost();
    socket->deleteLater();
}


void Esp32ClientTest::rejectsInvalidSensorAge()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);

    QSignalSpy errorSpy(&client, &Esp32Client::communicationError);
    QSignalSpy statusSpy(&client, &Esp32Client::statusReceived);

    QVERIFY(errorSpy.isValid());
    QVERIFY(statusSpy.isValid());

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(3000));
    QTcpSocket *socket = server.nextPendingConnection();
    if (socket == nullptr) {
        QFAIL("No pending connection available");
    }

    QVERIFY(socket->waitForReadyRead(3000));
    const QByteArray request = socket->readAll();
    QVERIFY(request.startsWith("GET /api/status HTTP/1.1"));

    const QByteArray jsonResponse = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": -1
            }
        ]
    })";

    const QByteArray httpResponse =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(jsonResponse.size()) +
        "\r\n"
        "Connection: close\r\n"
        "\r\n" +
        jsonResponse;

    socket->write(httpResponse);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    const QString errorMessage = errorSpy.takeFirst().at(0).toString();

    QCOMPARE(
        errorMessage,
        QStringLiteral("Invalid or missing fields in JSON response")
        );

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsInvalidSensorValue()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": "25.5",
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::rejectsEmptySensorId()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::rejectsInvalidHeaterPower()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": -1.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::rejectsHeaterPowerAboveMaximum()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 100.1,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::rejectsUnknownHeaterFault()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "unknown_fault",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::rejectsEmptyPrimarySensorId()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(errorSpy.count(), 1);
    QCOMPARE(statusSpy.count(), 0);

    QCOMPARE(
        errorSpy.constFirst().constFirst().toString(),
        QStringLiteral("Invalid or missing fields in JSON response"));
}

void Esp32ClientTest::acceptsStatusWithoutSensors()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": null,
        "target_temperature": 30.0,
        "heater_enabled": false,
        "sensor_ok": false,
        "heater_power": 0.0,
        "heater_fault": "none",
        "primary_sensor_id": null,
        "sensors": []
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(statusSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const DeviceStatus status =
        qvariant_cast<DeviceStatus>(statusSpy.constFirst().constFirst());

    QVERIFY(!status.temperature.has_value());
    QVERIFY(!status.primary_sensor_id.has_value());
    QVERIFY(status.sensors.isEmpty());
    QVERIFY(!status.sensor_ok);
    QCOMPARE(status.api_version, 1);
}

void Esp32ClientTest::preservesLastValidStatusAfterInvalidResponse()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    auto sendResponse = [&server](const QByteArray &body) {
        if (!server.waitForNewConnection(1000))
            return false;

        QTcpSocket *socket = server.nextPendingConnection();
        if (!socket)
            return false;

        if (!socket->waitForReadyRead(1000)) {
            socket->deleteLater();
            return false;
        }

        socket->readAll();

        const QByteArray response =
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                                "Connection: close\r\n"
                                                "\r\n" + body;

        socket->write(response);
        socket->flush();

        return true;
    };

    const QByteArray validBody = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    client.requestStatus();

    QVERIFY(sendResponse(validBody));

    QTRY_COMPARE(statusSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const QByteArray invalidBody = R"({
        "api_version": 1,
        "temperature": "invalid",
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 50.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": []
    })";

    client.requestStatus();

    QVERIFY(sendResponse(invalidBody));

    QTRY_COMPARE(errorSpy.count(), 1);

    QCOMPARE(statusSpy.count(), 1);
}

void Esp32ClientTest::acceptsMaximumHeaterPower()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())));

    QSignalSpy statusSpy(&client, &IDeviceClient::statusReceived);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.requestStatus();

    QVERIFY(server.waitForNewConnection(1000));

    QTcpSocket *socket = server.nextPendingConnection();
    QVERIFY(socket);

    QVERIFY(socket->waitForReadyRead(1000));
    socket->readAll();

    const QByteArray body = R"({
        "api_version": 1,
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true,
        "heater_power": 100.0,
        "heater_fault": "none",
        "primary_sensor_id": "sensor_1",
        "sensors": [
            {
                "id": "sensor_1",
                "value": 25.5,
                "age_ms": 100
            }
        ]
    })";

    const QByteArray response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: " + QByteArray::number(body.size()) + "\r\n"
                                            "Connection: close\r\n"
                                            "\r\n" + body;

    socket->write(response);
    socket->flush();

    QTRY_COMPARE(statusSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const DeviceStatus status =
        qvariant_cast<DeviceStatus>(statusSpy.constFirst().constFirst());

    QCOMPARE(status.heater_power, 100.0);
}

void Esp32ClientTest::startsHeaterSuccessfully()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    QVERIFY(commandSpy.isValid());
    QVERIFY(errorSpy.isValid());

    client.startHeater();

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/start HTTP/1.1"));

    sendCommandResponse(socket, R"({"running":true})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const QList<QVariant> arguments = commandSpy.takeFirst();

    QCOMPARE(arguments.size(), 2);
    QCOMPARE(arguments.at(0).toBool(), true);
    QVERIFY(arguments.at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::stopsHeaterSuccessfully()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    QVERIFY(commandSpy.isValid());
    QVERIFY(errorSpy.isValid());

    client.stopHeater();

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/stop HTTP/1.1"));

    sendCommandResponse(socket, R"({"running":false})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const QList<QVariant> arguments = commandSpy.takeFirst();

    QCOMPARE(arguments.size(), 2);
    QCOMPARE(arguments.at(0).toBool(), true);
    QVERIFY(arguments.at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::setsTargetTemperatureSuccessfully()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    QVERIFY(commandSpy.isValid());
    QVERIFY(errorSpy.isValid());

    client.setTargetTemperature(80.0);

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/target HTTP/1.1"));
    QVERIFY(request.contains("Content-Type: application/x-www-form-urlencoded"));
    QVERIFY(request.contains("value=80"));

    sendCommandResponse(socket, R"({"target":80.0})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const QList<QVariant> arguments = commandSpy.takeFirst();

    QCOMPARE(arguments.size(), 2);
    QCOMPARE(arguments.at(0).toBool(), true);
    QVERIFY(arguments.at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsUnexpectedStartResponse()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.startHeater();

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/start HTTP/1.1"));

    sendCommandResponse(socket, R"({"running":false})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsUnexpectedStopResponse()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.stopHeater();

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/stop HTTP/1.1"));

    sendCommandResponse(socket, R"({"running":true})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsUnexpectedTargetResponse()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.setTargetTemperature(80.0);

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/target HTTP/1.1"));

    sendCommandResponse(socket, R"({"target":79.0})");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsMalformedCommandResponse()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);
    QSignalSpy errorSpy(&client, &IDeviceClient::communicationError);

    client.startHeater();

    QByteArray request;
    QTcpSocket *socket = acceptCommandRequest(server, request);
    QVERIFY(socket);

    QVERIFY(request.startsWith("POST /api/heater/start HTTP/1.1"));

    sendCommandResponse(socket, R"({"running":)");

    QTRY_COMPARE(commandSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    socket->disconnectFromHost();
    socket->deleteLater();
}

void Esp32ClientTest::rejectsTargetTemperatureBelowMinimum()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);

    client.setTargetTemperature(-20.01);

    QTRY_COMPARE(commandSpy.count(), 1);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    QVERIFY(!server.waitForNewConnection(100));
}

void Esp32ClientTest::rejectsTargetTemperatureAboveMaximum()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);

    client.setTargetTemperature(105.01);

    QTRY_COMPARE(commandSpy.count(), 1);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    QVERIFY(!server.waitForNewConnection(100));
}

void Esp32ClientTest::rejectsNonFiniteTargetTemperature()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    Esp32Client client(
        QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()))
        );

    QSignalSpy commandSpy(&client, &IDeviceClient::commandFinished);

    client.setTargetTemperature(qQNaN());

    QTRY_COMPARE(commandSpy.count(), 1);

    QCOMPARE(commandSpy.at(0).at(0).toBool(), false);
    QVERIFY(!commandSpy.at(0).at(1).toString().isEmpty());

    QVERIFY(!server.waitForNewConnection(100));
}

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QCoreApplication app(argc, argv);
    Esp32ClientTest test;
    return QTest::qExec(&test, argc, argv);
}