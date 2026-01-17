#include "app_init.h"
#include "button/button.h"
#include "classifier/classifier.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include "drivers/atk_ms6dsv/atk_ms6dsv.h"
#include "drivers/ssd1306/ssd1306.h"
#include "drivers/ssd1306/ssd1306_fonts.h"
#include "mqtt/mqtt.h"
#include "mqtt/wifi/wifi_connect.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "stddef.h"
#include "tcxo.h"
#include "timer.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MAX_SAMPLE_NUM 100

static void get_payload_with_gesture(char *buf, size_t len, int gesture_ret) {
  sprintf(buf, "{\"gesture_index\": %d,\"gesture_name\": \"%s\"}", gesture_ret,
          "placeholder");
}

static void oled_display_acceleration(char *buf, size_t len, float *acc) {
  size_t buf_bytes = sizeof(char) * len;
  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "accx: %.3f", acc[0] / 1000.0);

  ssd1306_SetCursor(0, 0);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "accy: %.3f", acc[1] / 1000.0);

  ssd1306_SetCursor(0, 10);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "accz: %.3f", acc[2] / 1000.0);

  ssd1306_SetCursor(0, 20);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
}

static void oled_display_angular_rate(char *buf, size_t len, float *mdps) {
  size_t buf_bytes = sizeof(char) * len;
  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "dpsx: %.3f", mdps[0] / 1000.0);

  ssd1306_SetCursor(0, 30);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "dpsy: %.3f", mdps[1] / 1000.0);

  ssd1306_SetCursor(0, 40);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
  snprintf(buf, buf_bytes, "dpsz: %.3f", mdps[2] / 1000.0);

  ssd1306_SetCursor(0, 50);
  ssd1306_DrawString(buf, Font_7x10, White);

  memset(buf, 0, buf_bytes);
}

/**
 * @brief 魔杖 线程任务
 *
 * @param arg
 * @return void*
 */
static void *wand_task(const char *arg) {
  unused(arg);

  atk_ms6dsv_init();
  ssd1306_Init();
  ssd1306_SetDisplayOn(1);
  button_init();
  classifier_init();

  wifi_connect();
  mqtt_connect();

  int num_sample = 0;
  float acceleration_sampled[MAX_SAMPLE_NUM * 3] = {0};
  float angular_rate_sampled[MAX_SAMPLE_NUM * 3] = {0};

  float acceleration_mg[3] = {0};
  float angular_rate_mdps[3] = {0};
  char msg_buffer[256] = {0};

  int sample_begin_time = 0, sample_end_time = 0;

  unused(sample_begin_time);
  unused(angular_rate_sampled);

  while (1) {
    if (!button_state) {
      osal_msleep(30);
      continue;
    }
    if (num_sample == 0) {
      sample_begin_time = uapi_tcxo_get_ms();
    }
    if (atk_ms6dsv_read_acceleration_angular_rate(
            acceleration_mg, angular_rate_mdps) == ATK_MS6DSV_DATA_NOT_READY) {
      continue;
    }
    acceleration_sampled[num_sample * 3 + 0] = acceleration_mg[0] / 1000.0;
    acceleration_sampled[num_sample * 3 + 1] = acceleration_mg[1] / 1000.0;
    acceleration_sampled[num_sample * 3 + 2] = acceleration_mg[2] / 1000.0;
    angular_rate_sampled[num_sample * 3 + 0] = angular_rate_mdps[0] / 1000.0;
    angular_rate_sampled[num_sample * 3 + 1] = angular_rate_mdps[1] / 1000.0;
    angular_rate_sampled[num_sample * 3 + 2] = angular_rate_mdps[2] / 1000.0;
    num_sample++;
    if (num_sample == MAX_SAMPLE_NUM) {
      int ret = classifier_feed_input(acceleration_sampled, 3, MAX_SAMPLE_NUM);
      uint64_t infer_start_time = uapi_tcxo_get_ms();
      float confidences[CLASSIFIER_NUM_CLASS] = {0.};
      ret = classifier_infer(confidences, CLASSIFIER_NUM_CLASS);
      uint64_t infer_end_time = uapi_tcxo_get_ms();
      printf("$ inference cost %6d ms.\n", infer_end_time - infer_start_time);

      button_state = 0;
      num_sample = 0;
      sample_end_time = uapi_tcxo_get_ms();
      osal_printk("imu sample %d cost %d ms\n", MAX_SAMPLE_NUM,
                  sample_end_time - sample_begin_time);
      /** 置信度未达到阈值，手势识别无效 */
      if (confidences[ret] < CLASSIFIER_THRECONF * 100) {
        osal_printk(
            "confidence is not enough, gesture_idx: %d, threconf: %f\%\n", ret,
            (int)(CLASSIFIER_THRECONF * 100));
        continue;
      }
      // for (int i = 0; i < MAX_SAMPLE_NUM; i++) {
      //   // ? const char *restrict
      //   snprintf(
      //       msg_buffer, sizeof(msg_buffer),
      //       "IMU: x_acc=%.3f, y_acc=%.3f, z_acc=%.3f, pitch=%.3f, roll=%.3f,"
      //       " yaw=%.3f\n ",
      //       acceleration_sampled[3 * i + 0], acceleration_sampled[3 * i + 1],
      //       acceleration_sampled[3 * i + 2], angular_rate_sampled[3 * i + 0],
      //       angular_rate_sampled[3 * i + 1], angular_rate_sampled[3 * i +
      //       2]);
      //   // osal_printk("Hello.\n");
      //   osal_printk(msg_buffer);
      // }

      char topic[64] = {0};
      char payload[256] = {0};
      // snprintf(topic, sizeof(topic), "wand", ret);
      osal_printk("update ha state: %s\n", class_names[ret]);
      ha_mqtt_load_state_payload(payload, sizeof(payload), class_names[ret]);
      mqtt_publish(HA_STATE_TOPIC, payload);
    }

    // osal_msleep(10);
    // ssd1306_ClearOLED();
    // oled_display_acceleration(msg_buffer, sizeof(msg_buffer),
    // acceleration_mg); oled_display_angular_rate(msg_buffer,
    // sizeof(msg_buffer),
    //                           angular_rate_mdps);

    // ssd1306_UpdateScreen();
    // memset(msg_buffer, 0, sizeof(msg_buffer));
  }

  return NULL;
}

static void wand_entry(void) {
  osThreadAttr_t attr;

  attr.name = "Wand";
  attr.attr_bits = 0U;
  attr.cb_mem = NULL;
  attr.cb_size = 0U;
  attr.stack_mem = NULL;
  attr.stack_size = 0x3000;
  attr.priority = (osPriority_t)17;

  if (osThreadNew((osThreadFunc_t)wand_task, NULL, &attr) == NULL) {
    printf("Failed to create task thread.\n");
  }
}

app_run(wand_entry);