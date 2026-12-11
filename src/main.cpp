#include <QApplication>
#include "mainwindow.h"
int main(int argc,char** argv){ QApplication app(argc,argv); QCoreApplication::setOrganizationName("LabFT"); QCoreApplication::setApplicationName("QtBatchUninstaller"); MainWindow w; w.showMaximized(); return app.exec(); }
