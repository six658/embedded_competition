#ifndef NETWORKMANAGER_H
#define NETWORKMANAGER_H

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <ArduinoJson.h>

class NetworkManager {
public:
    NetworkManager(const char* ssid, const char* password,
                 const char* mqttServer, int mqttPort,
                 const char* clientId, const char* mqttUser,
                 const char* mqttPassword);
    
    void begin();
    void loop();
    bool publishData(const char* topic, const JsonDocument& doc);
    void setCallback(MQTT_CALLBACK_SIGNATURE);
    bool isConnected() const;
    unsigned long getCurrentTime();

private:
    void setupWiFi();
    void setupMQTT();
    void reconnectMQTT();
    void maintainConnections();

    // WiFi配置
    const char* _ssid;
    const char* _password;
    
    // MQTT配置
    const char* _mqttServer;
    int _mqttPort;
    const char* _clientId;
    const char* _mqttUser;
    const char* _mqttPassword;
    
    // 网络客户端对象
    WiFiClient _espClient;
    PubSubClient _client;
    WiFiUDP _ntpUDP;
    NTPClient _timeClient;
    
    // 连接状态
    bool _wifiConnected;
    bool _mqttConnected;
};

#endif