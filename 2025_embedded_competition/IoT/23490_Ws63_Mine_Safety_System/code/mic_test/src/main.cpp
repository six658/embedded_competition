#include <driver/i2s.h>
#include <Arduino.h>

// I2S 麦克风配置
#define I2S_MIC_BCLK  13  // Bit Clock
#define I2S_MIC_LRC   14  // LR Clock
#define I2S_MIC_DIN   15  // Data In

// I2S 扬声器配置
#define I2S_SPK_BCLK  13  // 可与麦克风共用 BCLK
#define I2S_SPK_LRC   14  // 可与麦克风共用 LRC
#define I2S_SPK_DOUT  16  // Data Out

void setup() {
  Serial.begin(115200);
  delay(1000);  // 增加延迟确保串口监视器有时间连接

  Serial.println("Initializing I2S...");

  // 初始化 I2S 麦克风（输入）
  i2s_config_t mic_i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX),
    .sample_rate = 16000,  // 16kHz 采样率
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // 单声道
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,     // 增加缓冲区数量提高稳定性
    .dma_buf_len = 1024,    // 增加缓冲区长度
    .use_apll = false
  };

  i2s_pin_config_t mic_pin_config = {
    .bck_io_num = I2S_MIC_BCLK,
    .ws_io_num = I2S_MIC_LRC,
    .data_out_num = I2S_PIN_NO_CHANGE,
    .data_in_num = I2S_MIC_DIN
  };

  esp_err_t err = i2s_driver_install(I2S_NUM_0, &mic_i2s_config, 0, NULL);
  if (err != ESP_OK) {
    Serial.println("Failed to install I2S microphone driver");
    return;
  }

  err = i2s_set_pin(I2S_NUM_0, &mic_pin_config);
  if (err != ESP_OK) {
    Serial.println("Failed to set I2S microphone pins");
    return;
  }

  // 初始化 I2S 扬声器（输出）
  i2s_config_t spk_i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 16000,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
    .communication_format = I2S_COMM_FORMAT_I2S,
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
    .dma_buf_count = 8,
    .dma_buf_len = 1024,
    .use_apll = false
  };

  i2s_pin_config_t spk_pin_config = {
    .bck_io_num = I2S_SPK_BCLK,
    .ws_io_num = I2S_SPK_LRC,
    .data_out_num = I2S_SPK_DOUT,
    .data_in_num = I2S_PIN_NO_CHANGE
  };

  err = i2s_driver_install(I2S_NUM_1, &spk_i2s_config, 0, NULL);
  if (err != ESP_OK) {
    Serial.println("Failed to install I2S speaker driver");
    return;
  }

  err = i2s_set_pin(I2S_NUM_1, &spk_pin_config);
  if (err != ESP_OK) {
    Serial.println("Failed to set I2S speaker pins");
    return;
  }

  Serial.println("I2S initialized successfully");
}

void loop() {
  int16_t mic_buffer[1024];  // 增大缓冲区
  size_t bytes_read;

  // 从麦克风读取音频数据
  esp_err_t err = i2s_read(I2S_NUM_0, (void*)mic_buffer, sizeof(mic_buffer), &bytes_read, portMAX_DELAY);
  if (err != ESP_OK) {
    Serial.println("Error reading from microphone");
    return;
  }

  // 确保读取到有效数据
  if (bytes_read == 0) {
    Serial.println("No data read from microphone");
    return;
  }

  // 放大音频数据（简单粗暴地乘以 2，并防止溢出）
  for (int i = 0; i < bytes_read / sizeof(int16_t); i++) {
    int32_t temp = (int32_t)mic_buffer[i] * 2;  // 使用中间变量防止溢出
    if (temp > INT16_MAX) {
      temp = INT16_MAX;
    } else if (temp < INT16_MIN) {
      temp = INT16_MIN;
    }
    mic_buffer[i] = (int16_t)temp;
  }

  // 输出到扬声器
  size_t bytes_written;
  err = i2s_write(I2S_NUM_1, (const void*)mic_buffer, bytes_read, &bytes_written, portMAX_DELAY);
  if (err != ESP_OK) {
    Serial.println("Error writing to speaker");
    return;
  }

  // 添加调试信息（每10次打印一次）
  static int counter = 0;
  if (counter++ % 10 == 0) {
    Serial.print("Audio stream active. Sample value: ");
    Serial.println(mic_buffer[0]);
  }
}