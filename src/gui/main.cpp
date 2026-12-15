#include <QApplication>

#include "MainWindow.hpp"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Лаборатория графов"));

    MainWindow window;
    window.show();
    return app.exec();
}
