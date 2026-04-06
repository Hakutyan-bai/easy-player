#include <QApplication>
#include "playerwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    PlayerWindow w;
    w.resize(1100, 700);
    w.show();

    return app.exec();
}
