#ifndef GYROSENSOR_H
#define GYROSENSOR_H

#include <SoftwareWire.h>
#include "MPU6050.h"
#include <SoftwareSerial.h>
#include "DS18B20.h"

#define WINDOW_SIZE 15          // 移动平均窗口大小
#define SAMPLE_BUFFER_SIZE 400  // 12秒数据缓冲(50Hz采样)

enum ActivityLevel {
    INACTIVE,      // 静止状态
    LOW_ACTIVITY,  // 低活跃度
    MEDIUM_ACTIVITY, 
    HIGH_ACTIVITY    
};

class GyroSensor {
public:
    GyroSensor(SoftwareWire& wire, int bluetoothTx = -1, int bluetoothRx = -1);
    bool begin();
    
    // 数据采集
    void readData(float& accelX, float& accelY, float& accelZ);
    void startNewAnalysisCycle();
    void addSampleToAnalysis();
    bool isAnalysisReady() const { return _analysisReady; }
    
    // 运动分析
    ActivityLevel analyzeActivity();
    int getActivityScore();
    
    // 蓝牙通信
    bool isBluetoothAvailable();
    char readBluetoothChar();
    void sendBluetoothMessage(const String& message);
    void processBluetoothCommand(const String& command);
    
    // 系统功能
    void setTemperatureSensor(DS18B20* sensor);
    void getCurrentStatus(String& status, float& temperature);

private:
    MPU6050 _mpu;
    DS18B20* _tempSensor;
    bool _initialized;
    SoftwareSerial* _bluetoothSerial;
    
    // 数据缓冲
    float _accelXWindow[WINDOW_SIZE] = {0};
    float _accelYWindow[WINDOW_SIZE] = {0};
    float _accelZWindow[WINDOW_SIZE] = {0};
    int _windowIndex = 0;
    
    float _accelXBuffer[SAMPLE_BUFFER_SIZE];
    float _accelYBuffer[SAMPLE_BUFFER_SIZE];
    float _accelZBuffer[SAMPLE_BUFFER_SIZE];
    int _sampleIndex = 0;
    bool _analysisReady = false;
    bool _bluetoothEnabled = false;

    // 校准参数
    float _accelOffsetX = 0;
    float _accelOffsetY = 0;
    float _accelOffsetZ = 0;
    
    void calibrateSensors();
    ActivityLevel classifyActivity(float energy);
    float calculateEnergy(float x, float y, float z);
};
#endif