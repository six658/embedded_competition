#include "atk_ms6dsv.h"
#include "chip_io.h"
#include "lsm6dsv16x_reg.h"

// #include <cstddef>
#include <i2c.h>
#include <osal_addr.h>
#include <osal_task.h>
#include <pinctrl.h>
#include <stdint.h>

// 驱动中提供的是八位 I2C 地址，这里右移一位
static uint8_t atk_ms6dsv_i2c_addr = LSM6DSV16X_I2C_ADD_L >> 1;
static lsm6dsv16x_fifo_status_t fifo_status;
static lsm6dsv16x_fifo_out_raw_t data_raw_fifo;
static float quat[4];

static uint32_t npy_halfbits_to_floatbits(uint16_t h) {
  uint16_t h_exp, h_sig;
  uint32_t f_sgn, f_exp, f_sig;

  h_exp = (h & 0x7c00u);
  f_sgn = ((uint32_t)h & 0x8000u) << 16;
  switch (h_exp) {
  case 0x0000u: /* 0 or subnormal */
    h_sig = (h & 0x03ffu);
    /* Signed zero */
    if (h_sig == 0) {
      return f_sgn;
    }
    /* Subnormal */
    h_sig <<= 1;
    while ((h_sig & 0x0400u) == 0) {
      h_sig <<= 1;
      h_exp++;
    }
    f_exp = ((uint32_t)(127 - 15 - h_exp)) << 23;
    f_sig = ((uint32_t)(h_sig & 0x03ffu)) << 13;
    return f_sgn + f_exp + f_sig;
  case 0x7c00u: /* inf or NaN */
    /* All-ones exponent and a copy of the significand */
    return f_sgn + 0x7f800000u + (((uint32_t)(h & 0x03ffu)) << 13);
  default: /* normalized */
    /* Just need to adjust the exponent and shift */
    return f_sgn + (((uint32_t)(h & 0x7fffu) + 0x1c000u) << 13);
  }
}

static float_t npy_half_to_float(uint16_t h) {
  union {
    float_t ret;
    uint32_t retbits;
  } conv;
  conv.retbits = npy_halfbits_to_floatbits(h);
  return conv.ret;
}

static void sflp2q(float quat[4], uint16_t sflp[3]) {
  float sumsq = 0;

  quat[0] = npy_half_to_float(sflp[0]);
  quat[1] = npy_half_to_float(sflp[1]);
  quat[2] = npy_half_to_float(sflp[2]);

  for (uint8_t i = 0; i < 3; i++)
    sumsq += quat[i] * quat[i];

  if (sumsq > 1.0f) {
    float n = sqrtf(sumsq);
    quat[0] /= n;
    quat[1] /= n;
    quat[2] /= n;
    sumsq = 1.0f;
  }

  quat[3] = sqrtf(1.0f - sumsq);
}

uint8_t atk_ms6dsv_read_acceleration_angular_rate(float *acc_mg,
                                                  float *angular_rate_mdps) {
  lsm6dsv16x_data_ready_t drdy;
  /* 获取数据就绪状态 */
  lsm6dsv16x_flag_data_ready_get(&atk_ms6dsv, &drdy);

  /* 检查数据就绪 */
  if (drdy.drdy_xl && drdy.drdy_gy) {
    int16_t raw_acc[3];
    lsm6dsv16x_acceleration_raw_get(&atk_ms6dsv, raw_acc);
    acc_mg[0] = lsm6dsv16x_from_fs2_to_mg(raw_acc[0]);
    acc_mg[1] = lsm6dsv16x_from_fs2_to_mg(raw_acc[1]);
    acc_mg[2] = lsm6dsv16x_from_fs2_to_mg(raw_acc[2]);

    int16_t raw_angular_rate[3];
    lsm6dsv16x_angular_rate_raw_get(&atk_ms6dsv, raw_angular_rate);
    angular_rate_mdps[0] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[0]);
    angular_rate_mdps[1] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[1]);
    angular_rate_mdps[2] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[2]);
  } else {
    // memset(acc_mg, 0, sizeof(float) * 3);
    // memset(angular_rate_mdps, 0, sizeof(float) * 3);
    return ATK_MS6DSV_DATA_NOT_READY;
  }
  return ATK_MS6DSV_SUCESS;
}

uint8_t atk_ms6dsv_read_acceleration(float *acc_mg) {
  lsm6dsv16x_data_ready_t drdy;
  /* 获取数据就绪状态 */
  lsm6dsv16x_flag_data_ready_get(&atk_ms6dsv, &drdy);

  /* 检查加速度数据就绪 */
  if (drdy.drdy_xl) {
    int16_t raw_acc[3];
    lsm6dsv16x_acceleration_raw_get(&atk_ms6dsv, raw_acc);
    acc_mg[0] = lsm6dsv16x_from_fs2_to_mg(raw_acc[0]);
    acc_mg[1] = lsm6dsv16x_from_fs2_to_mg(raw_acc[1]);
    acc_mg[2] = lsm6dsv16x_from_fs2_to_mg(raw_acc[2]);
  } else {
    memset(acc_mg, 0, sizeof(float) * 3);
    return ATK_MS6DSV_DATA_NOT_READY;
  }
  return ATK_MS6DSV_SUCESS;
}

uint8_t atk_ms6dsv_read_angular_rate(float *angular_rate_mdps) {
  lsm6dsv16x_data_ready_t drdy;
  /* 获取数据就绪状态 */
  lsm6dsv16x_flag_data_ready_get(&atk_ms6dsv, &drdy);

  /* 检查加速度数据就绪 */
  if (drdy.drdy_gy) {
    int16_t raw_angular_rate[3];
    lsm6dsv16x_angular_rate_raw_get(&atk_ms6dsv, raw_angular_rate);
    angular_rate_mdps[0] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[0]);
    angular_rate_mdps[1] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[1]);
    angular_rate_mdps[2] = lsm6dsv16x_from_fs2000_to_mdps(raw_angular_rate[2]);
  } else {
    memset(angular_rate_mdps, 0, sizeof(float) * 3);
    return ATK_MS6DSV_DATA_NOT_READY;
  }
  return ATK_MS6DSV_SUCESS;
}

static int32_t atk_ms6dsv_write(uint8_t addr, uint8_t reg, uint16_t len,
                                uint8_t *dat) {
  errcode_t ret;
  unsigned char *buf = osal_vmalloc(len + 1);
  // 拼装报文：reg_addr | data
  buf[0] = reg;
  for (int i = 0; i < len; ++i) {
    buf[i + 1] = dat[i];
  }

  i2c_data_t i2c_dat = {0};
  i2c_dat.send_buf = buf;
  i2c_dat.send_len = len + 1;
  ret = uapi_i2c_master_write(I2C_BUS_1, addr, &i2c_dat);
  osal_vfree(buf);

  if (ret != ERRCODE_SUCC) {
    return -1;
  }
  return ERRCODE_SUCC;
}

static int32_t atk_ms6dsv_read(uint8_t addr, uint8_t reg, uint16_t len,
                               uint8_t *dat) {
  errcode_t ret;
  // 先向从机写入要读取的寄存器地址
  i2c_data_t i2c_dat = {0};
  unsigned char buf[] = {reg};
  i2c_dat.send_buf = buf;
  i2c_dat.send_len = 1;
  ret = uapi_i2c_master_write(I2C_BUS_1, addr, &i2c_dat);
  if (ret != ERRCODE_SUCC) {
    return ret;
  }
  // 开始读取寄存器地址
  i2c_dat.receive_buf = dat;
  i2c_dat.receive_len = len;
  ret = uapi_i2c_master_read(I2C_BUS_1, addr, &i2c_dat);
  if (ret != ERRCODE_SUCC) {
    return ret;
  }
  return 0;
}

int32_t atk_ms6dsv_write_reg(void *handle, uint8_t reg, const uint8_t *dat,
                             uint16_t len) {
  UNUSED(handle);
  return atk_ms6dsv_write(atk_ms6dsv_i2c_addr, reg, len, (uint8_t *)dat);
}

int32_t atk_ms6dsv_read_reg(void *handle, uint8_t reg, uint8_t *dat,
                            uint16_t len) {
  UNUSED(handle);
  return atk_ms6dsv_read(atk_ms6dsv_i2c_addr, reg, len, dat);
}

void atk_ms6dsv_mdelay(uint32_t millisec) { osal_mdelay(millisec); }

static uint8_t atk_ms6dsv_hw_init(void) {
  /* i2c 初始化 */
  errcode_t ret = ERRCODE_SUCC;
  ret = uapi_pin_set_mode(ATK_MS6DSV_I2C_SCL_GPIO_PIN, LITEOS_MODE_PIN_I2C);
  ret = uapi_pin_set_mode(ATK_MS6DSV_I2C_SDA_GPIO_PIN, LITEOS_MODE_PIN_I2C);
  ret = uapi_i2c_master_init(LITEOS_I2C_MASTER_BUS_ID, ATK_MS6DSV_I2C_BAUDRATE,
                             LITEOS_I2C_MASTER_ADDR);

  if (ret != ERRCODE_SUCC) {
    return -1;
  }
  return 0;
}

static void atk_ms6dsv_configurate_senor_fusion_and_fifo_poolling(void) {
  /* 配置加速度计和陀螺仪的ODR */
  lsm6dsv16x_xl_data_rate_set(&atk_ms6dsv, LSM6DSV16X_ODR_AT_30Hz);
  lsm6dsv16x_gy_data_rate_set(&atk_ms6dsv, LSM6DSV16X_ODR_AT_30Hz);

  /* 配置加速度计和陀螺仪的量程 */
  lsm6dsv16x_xl_full_scale_set(&atk_ms6dsv, LSM6DSV16X_4g);
  lsm6dsv16x_gy_full_scale_set(&atk_ms6dsv, LSM6DSV16X_2000dps);

  lsm6dsv16x_fifo_sflp_raw_t fifo_sflp;
  lsm6dsv16x_sflp_gbias_t gbias;

  /* 配置FIFO的传感器融合数据批处理 */
  fifo_sflp.game_rotation = PROPERTY_ENABLE;
  fifo_sflp.gravity = PROPERTY_ENABLE;
  fifo_sflp.gbias = PROPERTY_ENABLE;
  lsm6dsv16x_fifo_sflp_batch_set(&atk_ms6dsv, fifo_sflp);

  /* 配置FIFO模式 */
  lsm6dsv16x_fifo_mode_set(&atk_ms6dsv, LSM6DSV16X_STREAM_MODE);

  /* 配置传感器融合参数 */
  lsm6dsv16x_sflp_data_rate_set(&atk_ms6dsv, LSM6DSV16X_SFLP_30Hz);
  lsm6dsv16x_sflp_game_rotation_set(&atk_ms6dsv, PROPERTY_ENABLE);
  gbias.gbias_x = 0.0f;
  gbias.gbias_y = 0.0f;
  gbias.gbias_z = 0.0f;
  lsm6dsv16x_sflp_game_gbias_set(&atk_ms6dsv, &gbias);

  /* 使能时间戳计数器 */
  lsm6dsv16x_timestamp_set(&atk_ms6dsv, PROPERTY_ENABLE);

  /* 配置FIFO阈值 */
  lsm6dsv16x_fifo_watermark_set(&atk_ms6dsv, 64);

  /* 配置FIFO的传感器批处理数据率 */
  lsm6dsv16x_fifo_xl_batch_set(&atk_ms6dsv, LSM6DSV16X_XL_BATCHED_AT_60Hz);
  lsm6dsv16x_fifo_gy_batch_set(&atk_ms6dsv, LSM6DSV16X_GY_BATCHED_AT_60Hz);
  lsm6dsv16x_fifo_timestamp_batch_set(&atk_ms6dsv, LSM6DSV16X_TMSTMP_DEC_8);
}

uint8_t atk_ms6dsv_init(void) {
  uint8_t lsm6dsv16x_id;
  lsm6dsv16x_reset_t rst;

  /* 初始化硬件接口 */
  atk_ms6dsv_hw_init();

  /* 校验ATK-MS6DSV模块ID */
  lsm6dsv16x_device_id_get(&atk_ms6dsv, &lsm6dsv16x_id);
  if (lsm6dsv16x_id != LSM6DSV16X_ID) {
    return -1;
  }

  /* 复位ATK-MS6DSV模块 */
  lsm6dsv16x_reset_set(&atk_ms6dsv, LSM6DSV16X_RESTORE_CTRL_REGS);
  do {
    lsm6dsv16x_reset_get(&atk_ms6dsv, &rst);
  } while (rst != LSM6DSV16X_READY);

  // atk_ms6dsv_configurate_senor_fusion_and_fifo_poolling();

  /* 使能块数据更新功能 */
  lsm6dsv16x_block_data_update_set(&atk_ms6dsv, PROPERTY_ENABLE);

  /* 配置加速度计和陀螺仪的ODR */
  lsm6dsv16x_xl_data_rate_set(&atk_ms6dsv, LSM6DSV16X_ODR_AT_60Hz);
  lsm6dsv16x_gy_data_rate_set(&atk_ms6dsv, LSM6DSV16X_ODR_AT_60Hz);

  /* 配置加速度计和陀螺仪的量程 */
  lsm6dsv16x_xl_full_scale_set(&atk_ms6dsv, LSM6DSV16X_2g);
  lsm6dsv16x_gy_full_scale_set(&atk_ms6dsv, LSM6DSV16X_2000dps);

  /* 配置滤波器 */
  lsm6dsv16x_filt_settling_mask_t filt_settling_mask;
  filt_settling_mask.drdy = PROPERTY_ENABLE;
  filt_settling_mask.irq_xl = PROPERTY_ENABLE;
  filt_settling_mask.irq_g = PROPERTY_ENABLE;
  lsm6dsv16x_filt_settling_mask_set(&atk_ms6dsv, filt_settling_mask);
  lsm6dsv16x_filt_gy_lp1_set(&atk_ms6dsv, PROPERTY_ENABLE);
  lsm6dsv16x_filt_gy_lp1_bandwidth_set(&atk_ms6dsv, LSM6DSV16X_GY_ULTRA_LIGHT);
  lsm6dsv16x_filt_xl_lp2_set(&atk_ms6dsv, PROPERTY_ENABLE);
  lsm6dsv16x_filt_xl_lp2_bandwidth_set(&atk_ms6dsv, LSM6DSV16X_XL_STRONG);

  return 0;
}

// 为驱动代码配置所需的接口
stmdev_ctx_t atk_ms6dsv = {
    .write_reg = atk_ms6dsv_write_reg,
    .read_reg = atk_ms6dsv_read_reg,
    .mdelay = atk_ms6dsv_mdelay,
    .handle = (void *)NULL,
};