#include <QCoreApplication>
#include <QDebug> // 用于打印调试信息

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    // 打印测试信息
    qDebug() << "Hello, Qt C++! 环境配置成功！";

    return a.exec(); // 对于控制台程序，通常直接 return 0; 即可
}