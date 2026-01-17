#include "bsp_beep.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include <hi_types.h>
#include <hi3861_platform.h>

// 使用全局GPIO索引代替自定义定义
#define BEEP_PIN HI_GPIO_IDX_14  // 使用SDK标准定义


