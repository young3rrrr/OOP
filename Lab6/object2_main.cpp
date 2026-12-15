#include "object2_window.h"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    Object2Window window;
    if (!window.startServer()) {
        return 1;
    }
    window.show();
    return app.exec();
}
