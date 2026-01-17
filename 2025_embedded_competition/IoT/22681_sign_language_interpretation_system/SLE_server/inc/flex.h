#ifndef FLEX_H
#define FLEX_H

#include "pinctrl.h"
#include "adc.h"
#include "adc_porting.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "tcxo.h"

#define FINGER_THUMB 0
#define FINGER_INDEX 1
#define FINGER_MIDDLE 2
#define FINGER_RING 3
#define FINGER_PINKY 4

#define MAX_GROUPS_PER_SECOND 5
#define FINGERS_PER_GROUP 5

extern uint8_t flex_data[MAX_GROUPS_PER_SECOND][FINGERS_PER_GROUP];

void flex_sensors_init(void);

void flex_sensors_update(void);

uint8_t flex_get_angle(uint8_t finger);

uint16_t flex_get_raw_value(uint8_t finger);

typedef struct
{
    uint8_t adc_channel;
    uint16_t raw_value;
    uint8_t angle;
    uint16_t min_value;
    uint16_t max_value;
    char *name;
    char *type;
} flex_sensor_t;

extern flex_sensor_t g_flex_sensors[5];

void flex_calibrate(uint8_t finger, uint16_t min_value, uint16_t max_value);

void flex_print_status(void);

void flex_start_entry(void);

void flex_print_angle(void);

#endif /* FLEX_H */