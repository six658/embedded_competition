#include "MQTTManager.h"
#include <QTimer>

MQTTManager::MQTTManager(QObject *parent)
    : QObject(parent)
{
    m_client = new MqttClient(this);
    initConnections();

    // 启动连接
    m_client->connectToBroker(BROKER_HOST, BROKER_PORT, CLIENT_ID);
}

void MQTTManager::initConnections()
{
    // 连接MQTT信号
    connect(m_client, &MqttClient::connected,this, &MQTTManager::onMqttConnected);
    connect(m_client, &MqttClient::disconnected,this, &MQTTManager::onMqttDisconnected);
    connect(m_client, &MqttClient::messageReceived,this, &MQTTManager::onMessageReceived);
    connect(m_client, &MqttClient::errorOccurred,this, &MQTTManager::onErrorOccurred);
}

// ==== MQTT事件处理 ====
void MQTTManager::onMqttConnected()
{
    qDebug() << "Broker connection established";

    // 连接成功后订阅主题
    // m_client->subscribe(SENSOR_TOPIC);
    // m_client->subscribe(CONTROL_TOPIC);

    // 发布初始消息
    m_client->publish("app/status", "Online");
}

void MQTTManager::onMqttDisconnected()
{
    qDebug() << "Broker connection lost";
    // 可在此实现重连逻辑
}

void MQTTManager::onMessageReceived(const QString &topic, const QString &message)
{
    qDebug() << "Received on [" << topic << "]:" << message;

    // 根据主题分发处理
    if(topic == SENSOR_TOPIC) {
        processSensorData(message);
    }
    else if(topic == CONTROL_TOPIC) {
        // 处理控制命令
        if(message == "RESTART") {
            qDebug() << "Received restart command";
        }
    }
}

void MQTTManager::onErrorOccurred(const QString &error)
{
    qCritical() << "MQTT Error:" << error;
    // 实际项目中应添加错误恢复逻辑
}

// ==== 业务逻辑处理 ====
void MQTTManager::processSensorData(const QString &data)
{
    bool ok;
    double value = data.toDouble(&ok);

    if(ok) {
        qDebug() << "Processing sensor value:" << value;
        // 触发业务处理...

        // 示例：温度超过阈值时发布告警
        if(value > 30.0) {
            m_client->publish("alerts/overheat", data);
        }
    }
}

void MQTTManager::publishControlCommand(const QString& command) {
    if (!m_client || !m_client->isConnected()) {
        qWarning() << "Cannot send command - MQTT not connected";
        return;
    }

    // 发布到控制主题
    m_client->publish(CONTROL_TOPIC, command);
    // qDebug() << "Sent control command:" << command;
}
