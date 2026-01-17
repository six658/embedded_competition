#include "GyroSensor.h"
#include <math.h>

GyroSensor::GyroSensor(SoftwareWire& wire, int bluetoothTx, int bluetoothRx) 
    : _mpu(wire), _tempSensor(nullptr), _initialized(false) {
    if (bluetoothTx != -1 && bluetoothRx != -1) {
        _bluetoothSerial = new SoftwareSerial(bluetoothRx, bluetoothTx);
    }
}

bool GyroSensor::begin() {
    Serial.println("[MPU6050] Initializing...");
    _mpu.initialize();
    
    if (!_mpu.testConnection()) {
        Serial.println("[MPU6050] Connection failed!");
        return false;
    }
    
    // 使用库支持的配置方法
    _mpu.setFullScaleAccelRange(0); // 0=±2g, 1=±4g, 2=±8g, 3=±16g
    _mpu.setFullScaleGyroRange(0);  // 0=±250°/s
    
    // calibrateSensors();
    
    if (_bluetoothSerial) {
        _bluetoothEnabled = true;
        _bluetoothSerial->begin(115200);
        Serial.println("[BT] Ready at 115200 baud");
    }
    
    _initialized = true;
    return true;
}

void GyroSensor::calibrateSensors() {
    const int samples = SAMPLE_BUFFER_SIZE;
    float sumX = 0, sumY = 0, sumZ = 0;
    
    Serial.println("[CAL] Starting calibration (keep sensor stable)...");
    for(int i = 0; i < samples; i++) {
        int16_t ax, ay, az, gx, gy, gz;
        _mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);  // 使用 getMotion6 替代 getAcceleration
        
        sumX += ax / 16384.0f;
        sumY += ay / 16384.0f;
        sumZ += az / 16384.0f;
        
        if(i % 100 == 0) Serial.print(".");
        delay(10);
    }
    
    _accelOffsetX = sumX / samples;
    _accelOffsetY = sumY / samples;
    _accelOffsetZ = (sumZ / samples) - 1.0f; // 补偿重力
    
    Serial.printf("\n[CAL] Offsets: X=%.3fg, Y=%.3fg, Z=%.3fg\n", 
                 _accelOffsetX, _accelOffsetY, _accelOffsetZ);
}

void GyroSensor::readData(float& accelX, float& accelY, float& accelZ) {
    if (!_initialized) return;
    
    int16_t ax, ay, az, gx, gy, gz;
    _mpu.getMotion6(&ax, &ay, &az, &gx, &gy, &gz);
    
    // 转换为g单位（±2g范围时16384 LSB/g）
    float rawAccelX = ax / 16384.0f - _accelOffsetX;
    float rawAccelY = ay / 16384.0f - _accelOffsetY;
    float rawAccelZ = az / 16384.0f - _accelOffsetZ;
    
    // 移动平均滤波
    _accelXWindow[_windowIndex] = rawAccelX;
    _accelYWindow[_windowIndex] = rawAccelY;
    _accelZWindow[_windowIndex] = rawAccelZ;
    _windowIndex = (_windowIndex + 1) % WINDOW_SIZE;
    
    accelX = accelY = accelZ = 0;
    for(int i = 0; i < WINDOW_SIZE; i++) {
        accelX += _accelXWindow[i];
        accelY += _accelYWindow[i];
        accelZ += _accelZWindow[i];
    }
    accelX /= WINDOW_SIZE;
    accelY /= WINDOW_SIZE;
    accelZ /= WINDOW_SIZE;
    
    //Serial.printf("Calibrated: X=%.2fg, Y=%.2fg, Z=%.2fg\n", accelX, accelY, accelZ);
}

void GyroSensor::startNewAnalysisCycle() {
    _sampleIndex = 0;
    _analysisReady = false;
}

void GyroSensor::addSampleToAnalysis() {
    if (_sampleIndex >= SAMPLE_BUFFER_SIZE) return;
    
    float accelX, accelY, accelZ;
    readData(accelX, accelY, accelZ);
    
    _accelXBuffer[_sampleIndex] = accelX;
    _accelYBuffer[_sampleIndex] = accelY;
    _accelZBuffer[_sampleIndex] = accelZ;
    
    _sampleIndex++;
    if (_sampleIndex >= SAMPLE_BUFFER_SIZE) {
        _analysisReady = true;
    }
}

ActivityLevel GyroSensor::classifyActivity(float energy) {
    if (energy < 0.02f) return LOW_ACTIVITY;
    if (energy < 0.3f) return MEDIUM_ACTIVITY;
    return HIGH_ACTIVITY;
}

ActivityLevel GyroSensor::analyzeActivity() {
    if (!_analysisReady) return LOW_ACTIVITY;
    
    float totalEnergy = 0;
    for (int i = 0; i < SAMPLE_BUFFER_SIZE; i++) {
        float accelMag = sqrt(_accelXBuffer[i]*_accelXBuffer[i] + 
                             _accelYBuffer[i]*_accelYBuffer[i] + 
                             _accelZBuffer[i]*_accelZBuffer[i]);
        totalEnergy += max(0.0f, accelMag - 1.0f);
    }
    return classifyActivity(totalEnergy / SAMPLE_BUFFER_SIZE);
}

int GyroSensor::getActivityScore() {
    if (!_analysisReady) return 0;
    
    float totalEnergy = 0;
    for (int i = 0; i < SAMPLE_BUFFER_SIZE; i++) {
        float accelMag = sqrt(_accelXBuffer[i]*_accelXBuffer[i] + 
                             _accelYBuffer[i]*_accelYBuffer[i] + 
                             _accelZBuffer[i]*_accelZBuffer[i]);
        totalEnergy += max(0.0f, accelMag - 1.0f);
    }
    return constrain((int)((totalEnergy / SAMPLE_BUFFER_SIZE) * 200), 0, 100);
}

void GyroSensor::setTemperatureSensor(DS18B20* sensor) {
    _tempSensor = sensor;
}

float GyroSensor::calculateEnergy(float x, float y, float z) {
    float mag = sqrt(x*x + y*y + z*z);
    return max(0.0f, mag - 1.0f); // 减去重力基准
}

void GyroSensor::getCurrentStatus(String& status, float& temperature) {
    if (!_initialized || !_tempSensor) {
        status = "ERROR";
        temperature = -999;
        return;
    }
    
    float accelX, accelY, accelZ;
    readData(accelX, accelY, accelZ);
    
    float accelMag = sqrt(accelX*accelX + accelY*accelY + accelZ*accelZ) - 1.0;
    accelMag = max(0.0f, accelMag);
    
    ActivityLevel level = classifyActivity(accelMag);
    temperature = _tempSensor->readTempC();
    
    switch(level) {
        case LOW_ACTIVITY: status = "mode3"; break;
        case MEDIUM_ACTIVITY: status = "mode2"; break;
        case HIGH_ACTIVITY: status = "mode1"; break;
    }
    
    int score = (int)(accelMag * 200);
    status += "," + String(constrain(score, 0, 100));

    // 计算重力补偿后的加速度能量
    float gravityCompensated = sqrt(
        pow(accelX - _accelOffsetX, 2) + 
        pow(accelY - _accelOffsetY, 2) + 
        pow(accelZ - _accelOffsetZ - 1.0f, 2)  // 减去理论重力
    );
    accelMag = max(0.0f, gravityCompensated);  // 确保非负
}

void GyroSensor::processBluetoothCommand(const String& command) {
    if (command.equalsIgnoreCase("WORK")) {
        float accelX, accelY, accelZ;
        readData(accelX, accelY, accelZ); // 读取实时数据
        
        float accelMag = sqrt(accelX*accelX + accelY*accelY + accelZ*accelZ) - 1.0;
        accelMag = max(0.0f, accelMag);
        
        ActivityLevel level = classifyActivity(accelMag);
        float temperature = _tempSensor ? _tempSensor->readTempC() : -999;

        int score = (int)(accelMag * 200);
        String status = String(constrain(score, 0, 100));

        String response = String(level == HIGH_ACTIVITY ? "mode1" : 
                  (level == MEDIUM_ACTIVITY ? "mode2" : "mode3")) + 
            "," + status +
            "," + String(temperature, 1);
        
        sendBluetoothMessage(response);
    }
}

bool GyroSensor::isBluetoothAvailable() {
    return _bluetoothSerial && _bluetoothSerial->available();
}

char GyroSensor::readBluetoothChar() {
    return _bluetoothSerial ? _bluetoothSerial->read() : 0;
}

void GyroSensor::sendBluetoothMessage(const String& message) {
    if (!_bluetoothSerial) return;
    
    unsigned long start = millis();
    while (!_bluetoothSerial->availableForWrite() && millis() - start < 50) {
        yield();
    }
    _bluetoothSerial->println(message);
}