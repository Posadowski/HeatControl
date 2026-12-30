#include <QQuickStyle>
#include <QtQuickTest/quicktest.h>

#include "QuickTestSetup.h"

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    qputenv("QT_ANDROID_NO_EXIT_CALL", "1");
#endif

    QQuickStyle::setStyle("Basic");

    QuickTestSetup setup;

    return quick_test_main_with_setup(
        argc,
        argv,
        "TestsDashboardPage",
        QUICK_TEST_SOURCE_DIR,
        &setup
        );
}