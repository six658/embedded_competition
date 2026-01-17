#ifndef DS18B20_H
#define DS18B20_H

#include <OneWire.h>
#include <DallasTemperature.h>

class DS18B20 {
public:
    // 构造函数：指定数据引脚（默认D2）
    DS18B20(uint8_t pin = 2);
    
    // 初始化传感器
    void begin();
    
    // 读取温度（单位：℃）
    float readTempC(uint8_t deviceIndex = 0);
    
    // 获取总线上传感器数量
    uint8_t getDeviceCount();

private:
    OneWire _oneWire;          // 单总线对象
    DallasTemperature _sensors; // Dallas库对象
};

#endif