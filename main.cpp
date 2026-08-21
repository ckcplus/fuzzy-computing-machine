#include "MainWindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName("AI Assistant");
    a.setOrganizationName("AiAssistant");
    a.setStyle(QStyleFactory::create("Fusion"));

    MainWindow w;
    w.show();
    return QApplication::exec();
}
