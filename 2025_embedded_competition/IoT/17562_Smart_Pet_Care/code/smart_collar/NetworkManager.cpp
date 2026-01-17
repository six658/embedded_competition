#include "NetworkManager.h"

NetworkManager::NetworkManager(const char* ssid, const char* password,
                             const char* mqttServer, int mqttPort,
                             const char* clientId, const char* mqttUser,
                             const char* mqttPassword)
    : _ssid(ssid), _password(password),
      _mqttServer(mqttServer), _mqttPort(mqttPort),
      _clientId(clientId), _mqttUser(mqttUser),
      _mqttPassword(mqttPassword),
      _timeClient(_ntpUDP, "pool.ntp.org", 28800),
      _client(_espClient) {
    _wifiConnected = false;
    _mqttConnected = false;
}

void NetworkManager::begin() {
    Serial.begin(115200);
    setupWiFi();
    _timeClient.begin();
    setupMQTT();
}

void NetworkManager::loop() {
    _timeClient.update();
    maintainConnections();
    _client.loop();
}

bool NetworkManager::publishData(const char* topic, const JsonDocument& doc) {
    if (!_client.connected()) {
        return false;
    }
    
    char jsonBuffer[512];
    serializeJson(doc, jsonBuffer);
    return _client.publish(topic, jsonBuffer);
}

void NetworkManager::setCallback(MQTT_CALLBACK_SIGNATURE) {
    _client.setCallback(callback);
}

bool NetworkManager::isConnected() const {
    return _wifiConnected && _mqttConnected;
}

unsigned long NetworkManager::getCurrentTime() {
    return _timeClient.getEpochTime();
}

void NetworkManager::setupWiFi() {
    Serial.print("\nConnecting to ");
    Serial.println(_ssid);
    
    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid, _password);
    
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    
    _wifiConnected = true;
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
}

void NetworkManager::setupMQTT() {
    _client.setServer(_mqttServer, _mqttPort);
    _client.setKeepAlive(120);
    reconnectMQTT();
}

void NetworkManager::reconnectMQTT() {
    while (!_client.connected()) {
        Serial.print("Attempting MQTT connection...");
        if (_client.connect(_clientId, _mqttUser, _mqttPassword)) {
            _mqttConnected = true;
            Serial.println("connected");
            if(_client.subscribe("$oc/devices/6860f08fd582f2001836425b_esp8266/sys/messages/down")) {
                Serial.println("Subscribe success");
            }
        } else {
            Serial.print("failed, rc=");
            Serial.print(_client.state());
            Serial.println(" try again in 5 seconds");
            delay(5000);
        }
    }
}

void NetworkManager::maintainConnections() {
    if (WiFi.status() != WL_CONNECTED) {
        _wifiConnected = false;
        Serial.println("WiFi connection lost. Reconnecting...");
        setupWiFi();
    }
    
    if (!_client.connected()) {
        _mqttConnected = false;
        reconnectMQTT();
    }
}
