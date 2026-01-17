#ifndef EXT_UTIL_H
#define EXT_UTIL_H

#include <stdint.h>
#include "sample_comm.h"

#define HI_PER_BASE         100
#define HI_OVEN_BASE        2 // Even base

/*
 * 矩形框坐标定义
 * Definition of rectangular box coordinates
 */
typedef struct RectBox {
    int xmin;
    int xmax;
    int ymin;
    int ymax;
} RectBox;

#endif
