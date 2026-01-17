#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "motor.h"

#define LEFT_MOTOR_IN1         4      
#define LEFT_MOTOR_IN2         5    
#define RIGHT_MOTOR_IN1        2      
#define RIGHT_MOTOR_IN2        3 
#define DELIVER_MOTOR_IN1      12      
#define DELIVER_MOTOR_IN2      13 
#define LEFT_MOTOR_PWM_IO      1
#define RIGHT_MOTOR_PWM_IO     0
#define DELIVER_MOTOR_PWM_IO   6
#define LEFT_PWM_PORT          1
#define RIGHT_PWM_PORT         0
#define DELIVER_PWM_PORT       6

void left_motor_ahead(void)
{
    uapi_pin_set_mode(DELIVER_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DELIVER_MOTOR_IN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(DELIVER_MOTOR_IN2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(DELIVER_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
}

void left_motor_back(void)
{
    
    uapi_pin_set_mode(DELIVER_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DELIVER_MOTOR_IN1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(DELIVER_MOTOR_IN2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(DELIVER_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);

}

// void deliver_motor_start(void)
// {
//     uapi_pin_set_mode(LEFT_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
//     uapi_pin_set_mode(LEFT_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
//     uapi_pin_set_mode(LEFT_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
//     uapi_gpio_set_dir(LEFT_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_dir(LEFT_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_dir(LEFT_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_val(LEFT_MOTOR_IN1, GPIO_LEVEL_HIGH);
//     uapi_gpio_set_val(LEFT_MOTOR_IN2, GPIO_LEVEL_LOW);
//     uapi_gpio_set_val(LEFT_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
// }

void right_motor_ahead(void)
{
    uapi_pin_set_mode(RIGHT_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(RIGHT_MOTOR_IN1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(RIGHT_MOTOR_IN2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(RIGHT_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
}

// void deeliver_motor_back(void)
// {
//     uapi_pin_set_mode(LEFT_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
//     uapi_pin_set_mode(LEFT_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
//     uapi_pin_set_mode(LEFT_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
//     uapi_gpio_set_dir(LEFT_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_dir(LEFT_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_dir(LEFT_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
//     uapi_gpio_set_val(LEFT_MOTOR_IN1, GPIO_LEVEL_LOW);
//     uapi_gpio_set_val(LEFT_MOTOR_IN2, GPIO_LEVEL_HIGH);
//     uapi_gpio_set_val(LEFT_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
// }

void left_motor_stop(void)
{
    uapi_pin_set_mode(DELIVER_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(DELIVER_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(DELIVER_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DELIVER_MOTOR_IN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(DELIVER_MOTOR_IN2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(DELIVER_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
}

void right_motor_back(void)
{
    uapi_pin_set_mode(RIGHT_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(RIGHT_MOTOR_IN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(RIGHT_MOTOR_IN2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(RIGHT_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
}

void right_motor_stop(void)
{
    uapi_pin_set_mode(RIGHT_MOTOR_IN1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_IN2, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(RIGHT_MOTOR_PWM_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_IN2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(RIGHT_MOTOR_PWM_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(RIGHT_MOTOR_IN1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(RIGHT_MOTOR_IN2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(RIGHT_MOTOR_PWM_IO, GPIO_LEVEL_HIGH);
}

void self_left(void)
{
    right_motor_ahead();
    left_motor_back();
}

void self_right(void)
{
    left_motor_ahead();
    right_motor_back();
}

void motor_stop(void)
{
    left_motor_stop();
    right_motor_stop();
}

void robotstatus(char *leftmotor,char *rightmotor)
{
    if(strcmp(leftmotor,"1")==0&&strcmp(rightmotor,"1")==0){
        left_motor_ahead();
        right_motor_ahead();
    }
    else if (strcmp(leftmotor,"2")==0&&strcmp(rightmotor,"2")==0)
    {
        left_motor_back();
        right_motor_back();
    }
    else if(strcmp(leftmotor,"2")==0&&strcmp(rightmotor,"1")==0)
    {
        self_left();
    }
    else if(strcmp(leftmotor,"1")==0&&strcmp(rightmotor,"2")==0)
    {
        self_right();
    }
    else if(strcmp(leftmotor,"2")==0&&strcmp(rightmotor,"2")==0)
    {
        motor_stop();
    }
}

// void deliverstatus(char *deliver)
// {
//     if(strcmp(deliver,"1")==0)
//     {
//         deliver_motor_start();
//     }
//     else if(strcmp(deliver,"2")==0)
//     {
//         deliver_motor_stop();
//     }
// }