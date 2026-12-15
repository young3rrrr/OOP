#include <QApplication>
#include "mainwindow.h"

// Точка входу в програму обробки растрових зображень (РГР, Варіант 5)
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    MainWindow window;
    window.show();

    return app.exec();
}
