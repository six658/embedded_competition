#pragma once

#include "Global.h"
#include <QObject>
#include <QtMqtt/qmqttclient.h>
#include <QtMqtt/qmqttglobal.h>
#include <QtMqtt/qmqttsubscription.h>
#include <QDebug>
#include <QTimer>
#include <QRandomGenerator>

/*MqttClient类只负责MQTT协议通信*/
class MqttClient : public QObject
{
    Q_OBJECT

public:
    explicit MqttClient(QObject *parent = nullptr);
    ~MqttClient();

    // 连接/断开连接
    void connectToBroker(const QString &host = "192.140.166.104",
                         quint16 port = 1883,
                         const QString &clientId = "");

    void disconnectFromBroker();
    bool isConnected() const;

    // 发布消息
    void publish(const QString &topic, const QString &message);
    // 订阅主题
    void subscribe(const QString &topic);

    // 取消订阅
    void unsubscribe(const QString &topic);
signals:
    // 声明信号
    void connected();
    void disconnected();
    void messageReceived(const QString &topic, const QString &message);
    void errorOccurred(const QString &error);

private slots:
    void updateConnectionState();
    void handleMessage(const QByteArray &message, const QMqttTopicName &topic);
    void handleError(QMqttClient::ClientError error);

private:
    QMqttClient *m_client;
};
