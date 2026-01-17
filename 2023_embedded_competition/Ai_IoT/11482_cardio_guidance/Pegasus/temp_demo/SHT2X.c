#include "SHT2X.h"

#include "iot_i2c.h"

void SHT2X_TEST(void)
{
  float temp, humi;

  SHT20_ReadData(&temp, &humi);
  printf("%f  %f \n", temp, humi);
}

#define SHT_TASK_STACKSIZE 0x1000
#define SHT_TASK_PRIOR 27
#define SHT_TASK_NAME "SHT_demo"

void *SHTRun(const char *param)
{
  while (1)
  {
    SHT2X_TEST();

    hi_sleep(500);
  }
}

void SHTDemo()
{
  osThreadAttr_t attr;

  attr.name = SHT_TASK_NAME;
  attr.attr_bits = 0U;
  attr.cb_mem = NULL;
  attr.cb_size = 0U;
  attr.stack_mem = NULL;
  attr.stack_size = SHT_TASK_STACKSIZE;
  attr.priority = SHT_TASK_PRIOR;

  if (osThreadNew((osThreadFunc_t)SHTRun, NULL, &attr) == NULL)
  {
    printf("[SHT] Failed to create sht demo!\n");
  }
}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
