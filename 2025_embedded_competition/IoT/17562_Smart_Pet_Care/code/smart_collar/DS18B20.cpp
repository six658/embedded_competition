#include "DS18B20.h"

// 构造函数：初始化单总线和Dallas库
DS18B20::DS18B20(uint8_t pin) : _oneWire(pin), _sensors(&_oneWire) {}

void DS18B20::begin() {
    _sensors.begin();  // 启动总线并扫描设备
}

float DS18B20::readTempC(uint8_t deviceIndex) {
    _sensors.requestTemperatures();  // 触发温度转换
    return _sensors.getTempCByIndex(deviceIndex); // 返回指定设备的温度
}

uint8_t DS18B20::getDeviceCount() {
    return _sensors.getDeviceCount(); // 返回检测到的传感器数量
}