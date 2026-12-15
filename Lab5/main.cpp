#include <QApplication>
#include "mainwindow.h"

// Точка входу в програму графічного редактора об'єктів
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow w;
    w.show();

    return app.exec();
}
