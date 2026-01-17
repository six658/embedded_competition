#include "mymqttclient.h"
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QMessageBox>
#include <QEventLoop>
mymqttclient::mymqttclient()
{
    //mqttclient = new QMqttClient;
    networkManager = new QNetworkAccessManager(this);
    mqttclient = new QMqttClient(this);
    // 建议在这里连接信号，如：
    // connect(mqttclient, &QMqttClient::messageReceived, this, &mymqttclient::onMessageReceived);
    // qDebug() << "mymqttclient 构造函数被调用，开始连接 messageReceived 信号";

}
void mymqttclient::mymqttInit(QString domainName, quint16 Port)
{
    if(mqttclient->state() != QMqttClient::Connected)
    {
        mqttclient->setHostname(domainName);
        mqttclient->setPort(Port);
        mqttclient->setClientId(CLIENTID);
        mqttclient->setUsername(USERNAME);
        mqttclient->setPassword(PASSWORD);
        mqttclient->keepAlive();
        mqttclient->cleanSession();
        mqttclient->connectToHost();
        qDebug()<<mqttclient->state()<<":"<<"表示连接成功！！！";
    }
    else
    {
        mqttclient->disconnectFromHost();
        qDebug()<<"连接失败";
    }
}
void mymqttclient::connectTOHuaWeiIOT(QString domainName, quint16 Port)
{
    mymqttInit(domainName,Port);
}
void mymqttclient::disConnectTOHuaWeiIOT()
{
    mqttclient->disconnectFromHost();
    qDebug()<<"disconnect huaweiIOT!!";
}
void mymqttclient::subPushTOHuaWeiIOT(QString pushContent)
{
    QByteArray qba = pushContent.toUtf8();
    qDebug() << "发布内容:" << pushContent;

    if(mqttclient->state() == QMqttClient::Connected)
    {
        auto publishResult = mqttclient->publish(QMqttTopicName(TOPIC), qba);

        if(!publishResult)
        {
            qDebug() << "发布成功";
        }
        else
        {
            qDebug() << "发布失败";
            qDebug() << "错误详情:" << mqttclient->error();
        }
    }
    else
    {
        qDebug() << "当前连接状态:" << mqttclient->state();
        qDebug() << "MQTT未连接";
    }
}

void mymqttclient::queryDeviceProperties()
{
    QString url = "https://cc98bee7b8.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/dc6b74d514914e48affdbd940a58fdf3/devices/67d4046e375e694aa6928402_dev1/shadow";

    QNetworkRequest request{QUrl(url)};

    QString token = getNewToken();
    request.setRawHeader("X-Auth-Token", token.toUtf8());
    request.setRawHeader("Content-Type", "application/json");

    QNetworkReply *reply = networkManager->get(request);
    connect(reply, &QNetworkReply::finished, this, [reply, this]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response_data = reply->readAll();
            qDebug() << "设备属性：" << response_data;

            // 解析 JSON 数据
            QJsonDocument doc = QJsonDocument::fromJson(response_data);
            if (!doc.isNull() && doc.isObject()) {
                QJsonObject rootObj = doc.object();
                if (rootObj.contains("shadow") && rootObj["shadow"].isArray()) {
                    QJsonArray shadowArray = rootObj["shadow"].toArray();
                    if (!shadowArray.isEmpty()) {
                        QJsonObject shadowObj = shadowArray[0].toObject();
                        if (shadowObj.contains("reported") && shadowObj["reported"].isObject()) {
                            QJsonObject reportedObj = shadowObj["reported"].toObject();
                            if (reportedObj.contains("properties") && reportedObj["properties"].isObject()) {
                                QJsonObject propertiesObj = reportedObj["properties"].toObject();

                                if (propertiesObj.contains("SHT31_T") && propertiesObj.contains("SHT31_H")&& propertiesObj.contains("light")&& propertiesObj.contains("stepmotor")) {
                                    double temperature = propertiesObj["SHT31_T"].toDouble();
                                    double humidity = propertiesObj["SHT31_H"].toDouble();
                                    bool fanState = propertiesObj["fan"].toInt() == 1;
                                    bool heaterState = propertiesObj["heater"].toInt() == 1;
                                    bool humidifierState = propertiesObj["humidifier"].toInt() == 1;
                                    bool lightState = propertiesObj["light"].toInt() == 1;
                                    // bool stepmotorState = propertiesObj["stepmotor"].toInt() == 1;
                                    currentlightState = lightState;  // 存储当前的 light 状态
                                    //currentstepmotorState = stepmotorState;
                                    //qDebug() << "Current light State from query: " << currentlightState;  // 输出当前灯状态
                                    // qDebug() << "Current stepmotor State from query: " << currentstepmotorState;  // 输出当前电机状态
                                    emit propertyReceived(temperature, humidity,fanState,heaterState,humidifierState,lightState);
                                } else {
                                    qDebug() << "not found in properties!";
                                }
                            } else {
                                qDebug() << "No 'properties' in reported!";
                            }
                        } else {
                            qDebug() << "No 'reported' in shadow!";
                        }
                    } else {
                        qDebug() << "'shadow' array is empty!";
                    }
                } else {
                    qDebug() << "'shadow' not found or is not an array!";
                }
            } else {
                qDebug() << "Failed to parse JSON from HTTP response!";
            }
        } else {
            qDebug() << "查询设备属性失败：" << reply->errorString();
            qDebug() << "HTTP 状态码：" << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        }
        reply->deleteLater();
    });
}


void mymqttclient::updatelightState(bool newlightState) {
    // API URL
    QString url = "https://cc98bee7b8.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/dc6b74d514914e48affdbd940a58fdf3/devices/67d4046e375e694aa6928402_dev1/properties";

    // 设置 HTTP 请求
    QNetworkRequest request{QUrl(url)};
    QString token = getNewToken();
    request.setRawHeader("X-Auth-Token", token.toUtf8());
    request.setRawHeader("Content-Type", "application/json");

    // 构造 JSON 数据
    QJsonObject properties;
    properties["light"] = newlightState ? 1 : 0;

    QJsonObject service;
    service["service_id"] = "hi3861";
    service["properties"] = properties;

    QJsonArray servicesArray;
    servicesArray.append(service);

    QJsonObject payload;
    payload["services"] = servicesArray;

    QJsonDocument doc(payload);
    QByteArray data = doc.toJson(QJsonDocument::Compact);

    // 发送 PUT 请求
    networkManager->put(request, data);
}

// void mymqttclient::updatestepmotorState(bool newstepmotorState) {
//     // API URL
//     QString url = "https://cc98bee7b8.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/dc6b74d514914e48affdbd940a58fdf3/devices/67d4046e375e694aa6928402_dev1/properties";

//     // 设置 HTTP 请求
//     QNetworkRequest request{QUrl(url)};
//     QString token = getNewToken();
//     request.setRawHeader("X-Auth-Token", token.toUtf8());
//     request.setRawHeader("Content-Type", "application/json");

//     // 构造 JSON 数据
//     QJsonObject properties;
//     properties["stepmotor"] = newstepmotorState ? 1 : 0;

//     QJsonObject service;
//     service["service_id"] = "hi3861";
//     service["properties"] = properties;

//     QJsonArray servicesArray;
//     servicesArray.append(service);

//     QJsonObject payload;
//     payload["services"] = servicesArray;

//     QJsonDocument doc(payload);
//     QByteArray data = doc.toJson(QJsonDocument::Compact);

//     // 发送 PUT 请求
//     networkManager->put(request, data);
// }

void mymqttclient::updateTemperatureHumidityLimits(double desired_temp,double desired_hum)
{
    // API URL, 替换为平台提供的接口地址
    QString url = "https://cc98bee7b8.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/dc6b74d514914e48affdbd940a58fdf3/devices/67d4046e375e694aa6928402_dev1/properties";

    // 设置 HTTP 请求
    QNetworkRequest request{QUrl(url)};
    QString token = getNewToken();
    request.setRawHeader("X-Auth-Token", token.toUtf8());
    request.setRawHeader("Content-Type", "application/json");

    // 构造 JSON 数据
    QJsonObject properties;
    properties["Desired_T"] = desired_temp;
    properties["Desired_H"] = desired_hum;


    QJsonObject service;
    service["service_id"] = "hi3861";  // 服务 ID，具体要根据平台需求来定
    service["properties"] = properties;

    QJsonArray servicesArray;
    servicesArray.append(service);

    QJsonObject payload;
    payload["services"] = servicesArray;

    QJsonDocument doc(payload);
    QByteArray data = doc.toJson(QJsonDocument::Compact);

    // 发送 PUT 请求
    networkManager->put(request, data);
}


//新增 每次获取token 因为token时效只有24h
QString mymqttclient::getNewToken() {
    QString url = "https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens";
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QJsonObject auth, identity, password, user, domain, scope, project;
    domain["name"] = "GT-2201_75328202";
    user["domain"] = domain;
    user["name"] = "GT-2201_75328202";
    user["password"] = "236587llp";
    password["user"] = user;
    identity["methods"] = QJsonArray{"password"};
    identity["password"] = password;
    auth["identity"] = identity;
    project["name"] = "cn-north-4";
    scope["project"] = project;
    auth["scope"] = scope;

    QJsonObject json;
    json["auth"] = auth;
    QJsonDocument doc(json);

    QNetworkAccessManager manager;
    QNetworkReply *reply = manager.post(request, doc.toJson());

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    if (reply->error() == QNetworkReply::NoError) {
        QVariant token = reply->rawHeader("X-Subject-Token");
        return token.toString();  // 返回新的 Token
    } else {
        qDebug() << "获取 Token 失败：" << reply->errorString();
        return "";
    }
}

void mymqttclient::updateStepMotorSteps(int angle,bool newstepmotorState)
{
    QString url = "https://cc98bee7b8.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/dc6b74d514914e48affdbd940a58fdf3/devices/67d4046e375e694aa6928402_dev1/properties";

    QNetworkRequest request{QUrl(url)};
    QString token = getNewToken();
    request.setRawHeader("X-Auth-Token", token.toUtf8());
    request.setRawHeader("Content-Type", "application/json");

    QJsonObject properties;
    properties["stepmotor"] =newstepmotorState ? 1 : 0;
    properties["flip_angle"] = angle;

    QJsonObject service;
    service["service_id"] = "hi3861";
    service["properties"] = properties;

    QJsonArray servicesArray;
    servicesArray.append(service);

    QJsonObject payload;
    payload["services"] = servicesArray;

    QJsonDocument doc(payload);
    QByteArray data = doc.toJson(QJsonDocument::Compact);

    networkManager->put(request, data);
}




//设备端待用
// void mymqttclient::onMessageReceived(const QByteArray &message, const QMqttTopicName &topic)
// {
//     qDebug() << "收到消息：" << message;
//     qDebug() << "Topic: " << topic;

//     qDebug() << "Received message:" << message;

//     // 解析JSON数据
//     QJsonDocument doc = QJsonDocument::fromJson(message);
//     if (!doc.isNull()) {
//         QJsonObject rootObj = doc.object();

//         // 检查是否包含"shadow"字段
//         if (rootObj.contains("shadow")) {
//             QJsonArray shadowArray = rootObj["shadow"].toArray();
//             if (!shadowArray.isEmpty()) {
//                 QJsonObject shadowObj = shadowArray[0].toObject();

//                 // 获取"reported"字段
//                 if (shadowObj.contains("reported")) {
//                     QJsonObject reportedObj = shadowObj["reported"].toObject();

//                     // 获取"properties"字段
//                     if (reportedObj.contains("properties")) {
//                         QJsonObject propertiesObj = reportedObj["properties"].toObject();

//                         // 提取温度和湿度
//                         if (propertiesObj.contains("SHT31_T") && propertiesObj.contains("SHT31_H")) {
//                             double temperature = propertiesObj["SHT31_T"].toDouble();
//                             double humidity = propertiesObj["SHT31_H"].toDouble();

//                             // 通过信号将温湿度数据发送到UI
//                             emit propertyReceived(temperature, humidity);
//                         } else {
//                             qDebug() << "SHT31_T or SHT31_H not found in properties!";
//                         }
//                     }
//                 }
//             }
//         }
//     } else {
//         qDebug() << "Failed to parse JSON!";
//     }
// }
