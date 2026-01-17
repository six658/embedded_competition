#ifndef KEY_DRIVER_H
#define KEY_DRIVER_H

#include "gpio.h"
#include "pinctrl.h"
#include "osal_task.h"
#include "osal_wait.h"
#include <stdbool.h>
#include <stdint.h>


#define USER_KEY_PIN GPIO_03


typedef enum {
    KEY_EVENT_NONE = 0,      
    KEY_EVENT_PRESSED,       
    KEY_EVENT_RELEASED       
} key_event_t;


typedef struct {
    pin_t pin;               
    bool active_low;         
} key_config_t;


typedef struct {
    key_config_t config;     
    bool last_pin_state;     
    key_event_t last_event;  
    bool is_initialized;     
} key_driver_t;


errcode_t key_driver_init(key_driver_t *driver, const key_config_t *config);
void key_driver_deinit(key_driver_t *driver);
key_event_t key_driver_get_event(key_driver_t *driver);
void key_driver_clear_event(key_driver_t *driver);
void key_driver_task(key_driver_t *driver);
bool key_driver_is_pressed(key_driver_t *driver);


extern key_driver_t g_key_driver;


errcode_t key_init(void);
key_event_t key_get_event(void);
void key_clear_event(void);
bool key_is_pressed(void);

#endif // KEY_DRIVER_H 