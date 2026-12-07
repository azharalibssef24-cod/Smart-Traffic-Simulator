#include "mainwindow.h"
#include <QApplication>
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.setStyleSheet("QWidget{font-family:'Segoe UI';font-size:13px;background:#172534;color:#e1eaf3;} QPushButton{padding:10px 16px;background:#285f7c;border-radius:5px;} QPushButton:disabled{background:#283744;color:#8091a3;} QSpinBox,QPlainTextEdit,QTableWidget{background:#101c29;padding:5px;} QHeaderView::section{background:#24384a;padding:6px;}");
    MainWindow window(app.arguments().contains("--smoke-test")); window.show();
    return app.exec();
}
