#include <QApplication>
#include <QCoreApplication>
#include "MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    // ЛР10: имена org/app для QStandardPaths::AppDataLocation.
    QCoreApplication::setOrganizationName("Justake206");
    QCoreApplication::setApplicationName("TaskTracker");

    MainWindow window;
    window.show();
    return app.exec();
}