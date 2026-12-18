#include <QApplication>
#include <QCoreApplication>
#include "MainWindow.h"
#include "../tests/test_simple.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("Justake206");
    QCoreApplication::setApplicationName("TaskTracker");

    // ЛР11+: самопроверки при запуске.
    runSelfTests();

    MainWindow window;
    window.show();
    return app.exec();
}