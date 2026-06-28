//初始化 Qt 应用 → 创建并显示主窗口 → 进入事件循环等待用户操作

#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}