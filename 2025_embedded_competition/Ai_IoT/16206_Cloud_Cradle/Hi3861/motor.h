#ifndef __MOTOR_H
#define __MOTOR_H

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

// Motor control constants
#define MOTOR_PWM_PORT_A 3         // PWM3_OUT, corresponds to GPIO00
#define MOTOR_PWM_PORT_B 4         // PWM4_OUT, corresponds to GPIO01
#define MOTOR_GPIO_A 0             // GPIO00
#define MOTOR_GPIO_B 1             // GPIO01
#define MOTOR_PWM_FREQUENCY 500000 // 500kHz PWM frequency

    /**
     * @brief Set motor speed and direction
     * @param speed Speed value (-100 to 100):
     *              Positive values - forward direction
     *              Negative values - reverse direction
     *              0 - stop motor
     */
    void MotorSetSpeed(int speed);

    /**
     * @brief Initialize motor control hardware (PWM and GPIO)
     * @note Should be called once during system initialization
     */
    void MotorInit(void);
    // int MotorRunForDuration(int speed, uint32_t duration_ms);
    void OpenWindow();
    void updateMotorState();
    void CloseWindow();
#ifdef __cplusplus
}
#endif

#endif