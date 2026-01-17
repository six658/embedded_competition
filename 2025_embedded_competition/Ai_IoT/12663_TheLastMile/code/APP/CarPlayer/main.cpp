#include "MainUI.h"

#include <QApplication>
#include "Global.h"


int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainUI w;
    w.show();
    // MQTTManager manager;// 创建MQTT管理器（自动触发连接）
    return a.exec();
}
