#include "key_driver.h"
#include "stdio.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "cmsis_os2.h"


key_driver_t g_key_driver = {0};


errcode_t key_driver_init(key_driver_t *driver, const key_config_t *config)
{
    if (driver == NULL || config == NULL) {
        return ERRCODE_FAIL;
    }

    
    driver->config = *config;
    driver->last_pin_state = false;
    driver->last_event = KEY_EVENT_NONE;
    driver->is_initialized = true;

    
    errcode_t ret = uapi_pin_set_mode(config->pin, HAL_PIO_FUNC_GPIO);
    if (ret != ERRCODE_SUCC) {
        printf("Failed to set pin mode: %d\n", ret);
        return ret;
    }

    
    uapi_gpio_init();

    
    ret = uapi_gpio_set_dir(config->pin, GPIO_DIRECTION_INPUT);
    if (ret != ERRCODE_SUCC) {
        printf("Failed to set GPIO direction: %d\n", ret);
        return ret;
    }

    
    gpio_level_t pin_level = uapi_gpio_get_val(config->pin);
    driver->last_pin_state = config->active_low ? 
                            (pin_level == GPIO_LEVEL_LOW) : 
                            (pin_level == GPIO_LEVEL_HIGH);

    printf("Key driver initialized on pin %d, initial state: %s\n", 
           config->pin, driver->last_pin_state ? "ACTIVE" : "INACTIVE");
    return ERRCODE_SUCC;
}


void key_driver_deinit(key_driver_t *driver)
{
    if (driver == NULL) {
        return;
    }

    driver->is_initialized = false;
    driver->last_pin_state = false;
    driver->last_event = KEY_EVENT_NONE;
}


key_event_t key_driver_get_event(key_driver_t *driver)
{
    if (driver == NULL || !driver->is_initialized) {
        return KEY_EVENT_NONE;
    }

    key_event_t event = driver->last_event;
    driver->last_event = KEY_EVENT_NONE; 
    return event;
}


void key_driver_clear_event(key_driver_t *driver)
{
    if (driver == NULL) {
        return;
    }
    driver->last_event = KEY_EVENT_NONE;
}


bool key_driver_is_pressed(key_driver_t *driver)
{
    if (driver == NULL || !driver->is_initialized) {
        return false;
    }

    
    gpio_level_t pin_level = uapi_gpio_get_val(driver->config.pin);
    bool current_state = driver->config.active_low ? 
                        (pin_level == GPIO_LEVEL_LOW) : 
                        (pin_level == GPIO_LEVEL_HIGH);
    
    return current_state;
}


void key_driver_task(key_driver_t *driver)
{
    if (driver == NULL || !driver->is_initialized) {
        return;
    }

    
    gpio_level_t pin_level = uapi_gpio_get_val(driver->config.pin);
    bool current_state = driver->config.active_low ? 
                        (pin_level == GPIO_LEVEL_LOW) : 
                        (pin_level == GPIO_LEVEL_HIGH);

    
    if (current_state != driver->last_pin_state) {
        if (current_state) {
            
            driver->last_event = KEY_EVENT_PRESSED;
            printf("[KEY] 按键按下检测到\r\n");
        } else {
            
            driver->last_event = KEY_EVENT_RELEASED;
            printf("[KEY] 按键释放检测到\r\n");
        }
        
        
        driver->last_pin_state = current_state;
    }
}


errcode_t key_init(void)
{
    key_config_t config = {
        .pin = USER_KEY_PIN,
        .active_low = true  
    };

    return key_driver_init(&g_key_driver, &config);
}

key_event_t key_get_event(void)
{
    return key_driver_get_event(&g_key_driver);
}

void key_clear_event(void)
{
    key_driver_clear_event(&g_key_driver);
}

bool key_is_pressed(void)
{
    return key_driver_is_pressed(&g_key_driver);
} 