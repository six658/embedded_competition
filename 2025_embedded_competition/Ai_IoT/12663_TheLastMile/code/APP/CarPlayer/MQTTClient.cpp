#include "MQTTClient.h"
#include <QRandomGenerator>
#include <QTimer>

MqttClient::MqttClient(QObject *parent)
    : QObject(parent), m_client(new QMqttClient(this))
{
    // 连接MQTT信号
    connect(m_client, &QMqttClient::stateChanged,
            this, &MqttClient::updateConnectionState);

    connect(m_client, &QMqttClient::errorChanged,
            this, &MqttClient::handleError);

    connect(m_client, &QMqttClient::messageReceived,
            this, &MqttClient::handleMessage);

    qDebug() << "MQTT Client created";
}

MqttClient::~MqttClient()
{
    if(m_client) {
        if (m_client->state() == QMqttClient::Connected) {
            m_client->disconnectFromHost();
        }
        delete m_client;
    }
    qDebug() << "MQTT Client destroyed";
}

void MqttClient::connectToBroker(const QString &host, quint16 port, const QString &clientId)
{
    if (m_client->state() == QMqttClient::Connected) {
        qWarning() << "Already connected to broker";
        return;
    }

    m_client->setHostname(host);
    m_client->setPort(port);

    m_client->setUsername("player");
    m_client->setPassword("player");

    if (clientId.isEmpty()) {
        m_client->setClientId("QtMqttClient_" + QString::number(QRandomGenerator::global()->generate()));
    } else {
        m_client->setClientId(clientId);
    }

    qDebug() << "Connecting to" << host << ":" << port;
    m_client->connectToHost();
}

void MqttClient::disconnectFromBroker()
{
    if (m_client->state() == QMqttClient::Connected) {
        m_client->disconnectFromHost();
    }
}

bool MqttClient::isConnected() const
{
    return m_client->state() == QMqttClient::Connected;
}

void MqttClient::publish(const QString &topic, const QString &message)
{
    if (m_client->state() != QMqttClient::Connected) {
        qWarning() << "Not connected to broker";
        emit errorOccurred("Not connected to broker");
        return;
    }

    qDebug() << "Publishing to" << topic << ":" << message;
    m_client->publish(topic, message.toUtf8());
}

void MqttClient::updateConnectionState()
{
    qDebug() << "Connection state changed to:" << m_client->state();

    if (m_client->state() == QMqttClient::Connected) {
        qDebug() << "Connected to broker!";
        emit connected();
    } else if (m_client->state() == QMqttClient::Disconnected) {
        qDebug() << "Disconnected from broker";
        emit disconnected();
    }
}

void MqttClient::handleMessage(const QByteArray &message, const QMqttTopicName &topic)
{
    QString msgString = QString::fromUtf8(message);
    qDebug() << "Received message:"
             << "\n  Topic:" << topic.name()
             << "\n  Message:" << msgString;

    emit messageReceived(topic.name(), msgString);
}

void MqttClient::handleError(QMqttClient::ClientError error)
{
    QString errorMsg;
    switch (error) {
    case QMqttClient::NoError: return;
    case QMqttClient::InvalidProtocolVersion: errorMsg = "Invalid MQTT protocol version"; break;
    case QMqttClient::IdRejected: errorMsg = "Client ID rejected"; break;
    case QMqttClient::ServerUnavailable: errorMsg = "Server unavailable"; break;
    case QMqttClient::BadUsernameOrPassword: errorMsg = "Bad username or password"; break;
    case QMqttClient::NotAuthorized: errorMsg = "Not authorized"; break;
    case QMqttClient::TransportInvalid: errorMsg = "Transport invalid"; break;
    case QMqttClient::ProtocolViolation: errorMsg = "Protocol violation"; break;
    case QMqttClient::UnknownError: errorMsg = "Unknown error"; break;
    default: errorMsg = "Unspecified error";
    }

    qWarning() << "MQTT Error:" << errorMsg;
    emit errorOccurred(errorMsg);
}

void MqttClient::subscribe(const QString &topic)
{
    if (m_client->state() != QMqttClient::Connected) {
        qWarning() << "Not connected to broker";
        emit errorOccurred("Not connected to broker");
        return;
    }

    auto subscription = m_client->subscribe(topic);
    if (!subscription) {
        qWarning() << "Failed to subscribe to" << topic;
        emit errorOccurred("Failed to subscribe to " + topic);
        return;
    }

    connect(subscription, &QMqttSubscription::messageReceived,
            this, [this, topic](const QMqttMessage &msg) {
                handleMessage(msg.payload(), topic);
            });

    qDebug() << "Subscribed to:" << topic;
}

void MqttClient::unsubscribe(const QString &topic)
{
    if (m_client->state() != QMqttClient::Connected) {
        qWarning() << "Not connected to broker";
        emit errorOccurred("Not connected to broker");
        return;
    }

    m_client->unsubscribe(topic);
    qDebug() << "Unsubscribed from:" << topic;
}
