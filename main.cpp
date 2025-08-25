#include "mainwindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("qtabletest");
    QApplication::setApplicationVersion("1.0");

    QWidget iconTmp;
    app.setWindowIcon(iconTmp.style()->standardIcon(QStyle::SP_FileIcon));

    QFont font("Lucida Grande", 12);
    app.setFont(font);

    MainWindow mainWindow;
    mainWindow.show();
    return app.exec();
}
