#include "QRTool.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QRTool w;
    w.show();
    return QCoreApplication::exec();
}
