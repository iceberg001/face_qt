#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include "AppManager.h"
#include "MainWindow.h"
#include "Common.h"

int main(int argc, char* argv[])
{
    QApplication a(argc, argv);
    a.setApplicationName(QStringLiteral("FaceAttendanceQt"));
    a.setApplicationVersion(QStringLiteral("1.0"));

    if (!AppManager::Instance().Init()) {
        QMessageBox::critical(nullptr, QStringLiteral("错误"),
                              QStringLiteral("数据库初始化失败，程序无法启动。"));
        return 1;
    }

    MainWindow w;
    w.show();

    int ret = a.exec();
    AppManager::Instance().Shutdown();
    return ret;
}
