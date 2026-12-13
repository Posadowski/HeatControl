#include "tst_esp32client.h"
#include <QtTest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>

#include "src/network/Esp32Client.h"

void Esp32ClientTest::receivesValidStatus()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));
    const QUrl baseUrl(
        QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort())
        );
    Esp32Client client(baseUrl);
    qRegisterMetaType<DeviceStatus>("DeviceStatus");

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
    "temperature": 25.5,
    "target_temperature": 30.0,
    "heater_enabled": true,
    "sensor_ok": true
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

    QCOMPARE(status.temperature, 25.5);
    QCOMPARE(status.target_temperature, 30.0);
    QCOMPARE(status.heater_enabled, true);
    QCOMPARE(status.sensor_ok, true);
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
        "temperature": "25.5",
        "target_temperature": 30.0,
        "heater_enabled": true,
        "sensor_ok": true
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
        "temperature": 25.5,
        "target_temperature": 30.0,
        "heater_enabled": true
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
    qRegisterMetaType<DeviceStatus>("DeviceStatus");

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
    qRegisterMetaType<DeviceStatus>("DeviceStatus");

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
    "temperature": 25.5,
    "target_temperature": 30.0,
    "heater_enabled": true,
    "sensor_ok": true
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

    QCOMPARE(status.temperature, 25.5);
    QCOMPARE(status.target_temperature, 30.0);
    QCOMPARE(status.heater_enabled, true);
    QCOMPARE(status.sensor_ok, true);
    socket->disconnectFromHost();
    socket->deleteLater();
}

QTEST_GUILESS_MAIN(Esp32ClientTest)