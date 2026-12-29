#include <QApplication>
#include "ToolbarWindow.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName("RL500Toolbar");
    QCoreApplication::setApplicationName("RL500Toolbar");

    ToolbarWindow window;
    window.show();
    return app.exec();
}
