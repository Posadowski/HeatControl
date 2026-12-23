#pragma once

#include <optional>
#include <QString>
#include <QVector>
#include <QtGlobal>

struct SensorStatus {
    QString id;
    std::optional<double> value;
    qint64 age_ms = 0;
};

struct DeviceStatus {
    int api_version = 0;

    std::optional<double> temperature;
    double target_temperature = 0.0;

    bool heater_enabled = false;
    bool sensor_ok = false;

    double heater_power = 0.0;
    QString heater_fault;

    std::optional<QString> primary_sensor_id;
    QVector<SensorStatus> sensors;
};
