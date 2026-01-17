#ifndef MYMQTTCLIENT_H
#define MYMQTTCLIENT_H
#include <QObject>
#include <QtMqtt/qmqttclient.h>
#include <QtMqtt/qmqttmessage.h>
#include <QtMqtt/qmqtttopicname.h>
#include <QHostInfo>
#include <QHostAddress>
#include <QByteArray>
#include "publicheader.h"
#include <QMqttTopicFilter>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QEventLoop>

class mymqttclient : public QObject
{
    Q_OBJECT
public:
    mymqttclient();
    void mymqttInit(QString domainName, quint16 Port);
    void connectTOHuaWeiIOT(QString domainName, quint16 Port);
    void subPushTOHuaWeiIOT(QString pushContent);
    void disConnectTOHuaWeiIOT();

    // 新增：查询设备属性
    void queryDeviceProperties();
    void updatelightState(bool newlightState);
    // void updatestepmotorState(bool newstepmotorState);
    void updateTemperatureHumidityLimits(double desired_temp,double desired_hum);
    QString getNewToken() ;

    bool getCurrentlightState() const { return currentlightState; }
    bool getCurrentstepmotorState() const { return currentstepmotorState; }
    void updateStepMotorSteps(int angle,bool newstepmotorState);


signals:
    // 新增：属性接收信号
    void propertyReceived(double temperature, double humidity,bool fanState,bool heaterState,bool humidifierState,bool lightState);

public slots:
              // 新增：消息接收处理
              //void onMessageReceived(const QByteArray &message, const QMqttTopicName &topic);

private:
    QMqttClient* mqttclient;
    QByteArray *msg;
    QNetworkAccessManager *networkManager;
    bool currentlightState;  // 保存当前的 light 状态
    bool currentstepmotorState;
};

#endif // MYMQTTCLIENT_H
