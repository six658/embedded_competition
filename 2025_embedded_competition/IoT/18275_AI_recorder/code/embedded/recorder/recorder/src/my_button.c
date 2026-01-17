#include "my_button.h"
#include "main.h"
#include "log.h"
#include "recorder_state.h"
#include "systick.h"
#include "hal_dma.h"
#include "i2s_for_mic.h"
#include "hal_sio.h"

// Button state variables to prevent double triggering
volatile bool record_button_pressed = false;
volatile bool stop_button_pressed = false;
volatile uint64_t last_record_press_time = 0;
volatile uint64_t last_stop_press_time = 0;
uint8_t time = 0; 
/**
 * Record button handler - starts recording when pressed
 */
void record_button_callback(pin_t pin, uintptr_t param)
{
    unused(param);
#if LOG_LEVEL < LOG_LEVEL_INFO
    LOG_UNUSED(pin); // 在低日志级别时避免未使用警告
#endif

    uint64_t current_time = uapi_systick_get_ms();

    // Check if button is already being processed or if debounce time hasn't passed
    if (record_button_pressed ||
        (current_time - last_record_press_time) < DEBOUNCE_DELAY_MS)
    {
        return;
    }

    // Set flag to prevent re-entry
    record_button_pressed = true;
    last_record_press_time = current_time;

    // Check if button is still pressed (debounce validation)
    if (uapi_gpio_get_val(RECORD_BUTTON_PIN) == GPIO_LEVEL_LOW)
    {
        time++;
        if( time > 2)
        {
            RECORDER_STATE = 1;
            LOG_INFO("Record button pressed (PIN:%d). Starting recording...", pin);
            // i2s_entry();
            // app_run(i2s_entry);
        }
    }

    // Reset flag after processing
    record_button_pressed = false;
}

/**
 * Stop button handler - stops current action (recording or playback)
 */
void stop_button_callback(pin_t pin, uintptr_t param)
{
    unused(param);
#if LOG_LEVEL < LOG_LEVEL_INFO
    LOG_UNUSED(pin); // 在低日志级别时避免未使用警告
#endif

    uint64_t current_time = uapi_systick_get_ms();

    // Check if button is already being processed or if debounce time hasn't passed
    if (stop_button_pressed ||
        (current_time - last_stop_press_time) < DEBOUNCE_DELAY_MS)
    {
        return;
    }

    // Set flag to prevent re-entry
    stop_button_pressed = true;
    last_stop_press_time = current_time;

    // Check if button is still pressed (debounce validation)
    if (uapi_gpio_get_val(STOP_BUTTON_PIN) == GPIO_LEVEL_LOW)
    {
        if (RECORDER_STATE == 3){
            RECORDER_STATE = 4;
        }
            
        LOG_INFO("Stop button pressed (PIN:%d). Stopping current action.", pin);
        // hal_sio_set_rx_enable(SIO_BUS_0, 0);
        // uapi_dma_close();
        // uapi_i2s_deinit(SIO_BUS_0); // 反初始化I2S
        // uapi_dma_deinit();          // 反初始化DMA
        // stop_i2s_task();
    }

    // Reset flag after processing
    stop_button_pressed = false;
}

/**
 * Initialize buttons and register interrupts
 */
errcode_t button_init(void)
{
    // Initialize GPIO subsystems
    uapi_pin_init();
    uapi_gpio_init();

    // Initialize button state variables
    record_button_pressed = false;
    stop_button_pressed = false;
    last_record_press_time = 0;
    last_stop_press_time = 0;

    // Configure pins
    uapi_pin_set_mode(RECORD_BUTTON_PIN, BUTTON_PIN_MODE);
    uapi_pin_set_mode(STOP_BUTTON_PIN, BUTTON_PIN_MODE);

    // Set input direction
    uapi_gpio_set_dir(RECORD_BUTTON_PIN, GPIO_DIRECTION_INPUT);
    uapi_gpio_set_dir(STOP_BUTTON_PIN, GPIO_DIRECTION_INPUT);

    // Register interrupt handlers
    if (uapi_gpio_register_isr_func(RECORD_BUTTON_PIN, GPIO_INTERRUPT_FALLING_EDGE,
                                    record_button_callback) != ERRCODE_SUCC)
    {
        uapi_gpio_unregister_isr_func(RECORD_BUTTON_PIN);
        LOG_ERROR("Failed to register record button interrupt");
        return ERRCODE_FAIL;
    }

    if (uapi_gpio_register_isr_func(STOP_BUTTON_PIN, GPIO_INTERRUPT_FALLING_EDGE,
                                    stop_button_callback) != ERRCODE_SUCC)
    {
        uapi_gpio_unregister_isr_func(STOP_BUTTON_PIN);
        LOG_ERROR("Failed to register stop button interrupt");
        return ERRCODE_FAIL;
    }

    // Enable interrupts
    uapi_gpio_enable_interrupt(RECORD_BUTTON_PIN);
    uapi_gpio_enable_interrupt(STOP_BUTTON_PIN);

    LOG_INFO("Button GPIO initialized successfully");
    return ERRCODE_SUCC;
}