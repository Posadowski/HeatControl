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
};