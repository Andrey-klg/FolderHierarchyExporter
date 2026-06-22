#include "mainwindow.h"
#include "direntry.h"

#include <QApplication>
#include <QMetaType>

int main(int argc, char *argv[]) {
    qRegisterMetaType<DirEntry>("DirEntry");
    qRegisterMetaType<QVector<DirEntry>>("QVector<DirEntry>");
    qRegisterMetaType<ExportOptions>("ExportOptions");

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("DirectoryExporter"));
    QApplication::setApplicationVersion(QStringLiteral("1.0"));

    MainWindow window;
    window.show();

    return app.exec();
}
