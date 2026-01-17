#pragma once

#include <QObject>
#include "MQTTClient.h"

class MQTTManager : public QObject
{
    Q_OBJECT
public:
    explicit MQTTManager(QObject *parent = nullptr);
    void initConnections();
    void publishControlCommand(const QString& command);  // 添加控制命令发布方法

private slots:
    // MQTT事件处理
    void onMqttConnected();
    void onMqttDisconnected();
    void onMessageReceived(const QString &topic, const QString &message);
    void onErrorOccurred(const QString &error);
    // 业务逻辑处理
    void processSensorData(const QString &data);

private:
    // 硬编码配置（实际项目可移至配置文件）
    const QString BROKER_HOST = "192.140.166.104";
    const quint16 BROKER_PORT = 1883;
    const QString CLIENT_ID = "player";
    const QString SENSOR_TOPIC = "app/temperature";
    const QString CONTROL_TOPIC = "app/control";
    MqttClient *m_client;  // MQTT客户端实例
};
