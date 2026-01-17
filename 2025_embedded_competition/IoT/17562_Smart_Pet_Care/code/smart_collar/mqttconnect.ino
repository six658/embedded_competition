#include <SoftwareWire.h>
#include "GyroSensor.h"
#include "DS18B20.h"

#define SCL_PIN 4
#define SDA_PIN 5
#define BT_TX 12
#define BT_RX 13
#define DS18B20_PIN 2

SoftwareWire myWire(SDA_PIN, SCL_PIN);
GyroSensor gyroSensor(myWire, BT_TX, BT_RX);
DS18B20 tempSensor(DS18B20_PIN);

enum OperationMode { MODE_SLEEP, MODE_WORK };
volatile OperationMode currentMode = MODE_WORK;

const long SAMPLE_INTERVAL = 50;    // 50Hz采样
const long REPORT_INTERVAL = 20000; // 30秒报告
unsigned long lastSampleTime = 0;
unsigned long lastReportTime = 0;

void handleBluetoothInterrupt() {
    static char receivedData[64];
    static int index = 0;
    
    while (gyroSensor.isBluetoothAvailable() && index < sizeof(receivedData)-1) {
        char c = gyroSensor.readBluetoothChar();
        Serial.println(c);
        if (c == '\n') {
            receivedData[index] = '\0';
            String command(receivedData);
            command.trim();
            Serial.println("[BT] Received: " + command);
            gyroSensor.processBluetoothCommand(command);
            index = 0;
        } else {
            receivedData[index++] = c;
        }
    }
}

void sendPeriodicReport() {
    String status;
    float temp;
    gyroSensor.getCurrentStatus(status, temp);
    
    String message = status + "," + String(temp, 1);
    Serial.println("[REPORT] " + message);
    gyroSensor.sendBluetoothMessage(message);
}

void setup() {
    Serial.begin(115200);
    while (!Serial) delay(10);
    
    Serial.println("\nSystem Initializing...");
    
    if (!gyroSensor.begin()) {
        Serial.println("[ERROR] MPU6050 initialization failed!");
        while(1);
    }
    
    tempSensor.begin();
    gyroSensor.setTemperatureSensor(&tempSensor);
    gyroSensor.startNewAnalysisCycle();
    
    Serial.println("System Ready. Mode: WORK");
}

void loop() {
    unsigned long currentTime = millis();

    // 1. 优先处理蓝牙指令
    if (gyroSensor.isBluetoothAvailable()) {
        handleBluetoothInterrupt();
    }

    // 2. 工作模式下的数据采集
    if (currentMode == MODE_WORK) {
        // 高频采样
        if (currentTime - lastSampleTime >= SAMPLE_INTERVAL) {
            lastSampleTime = currentTime;
            gyroSensor.addSampleToAnalysis();
        }

        // 定时报告
        if (currentTime - lastReportTime >= REPORT_INTERVAL) {
            lastReportTime = currentTime;
            if (gyroSensor.isAnalysisReady()) {
                sendPeriodicReport();
                gyroSensor.startNewAnalysisCycle();
                Serial.println("[SYSTEM] Started new analysis cycle");
            }
        }
    }

    // 3. 系统维护
    yield();
}