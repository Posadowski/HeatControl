#include "WindowsInstaller.h"

#include <QCoreApplication>

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);

    WindowsInstaller installer;
    return installer.run(argc, argv);
}
