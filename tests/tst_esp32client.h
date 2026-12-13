#pragma once

#include <QObject>

class Esp32ClientTest : public QObject
{
    Q_OBJECT

private slots:
    void receivesValidStatus();
    void rejectsInvalidFieldType();
    void rejectsMissingField();
    void rejectsMalformedJson();
    void handlesHttpError();
    void ignoresRequestWhilePending();
};