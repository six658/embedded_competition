

#ifndef HAL_BSP_IMU660RA_H
#define HAL_BSP_IMU660RA_H

#include "cmsis_os2.h"
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include "errcode.h"


#define IMU660RA_I2C_ADDR 0x69      
#define IMU660RA_I2C_IDX 1          
#define IMU660RA_I2C_SPEED 400000   
#define I2C_MASTER_ADDR 0x0


#define I2C_SCL_MASTER_PIN 16
#define I2C_SDA_MASTER_PIN 15
#define CONFIG_PIN_MODE 2


#define IMU660RA_CHIP_ID            0x00
#define IMU660RA_PWR_CONF           0x7C
#define IMU660RA_PWR_CTRL           0x7D
#define IMU660RA_INIT_CTRL          0x59
#define IMU660RA_INIT_DATA          0x5E
#define IMU660RA_INT_STA            0x21
#define IMU660RA_ACC_ADDRESS        0x0C
#define IMU660RA_GYRO_ADDRESS       0x12
#define IMU660RA_ACC_CONF           0x40
#define IMU660RA_ACC_RANGE          0x41
#define IMU660RA_GYR_CONF           0x42
#define IMU660RA_GYR_RANGE          0x43


#define IMU660RA_ACC_SAMPLE         0x02    
#define IMU660RA_GYR_SAMPLE         0x00    


#define IMU660RA_CHIP_ID_VAL        0x24    
#define IMU660RA_TIMEOUT_COUNT      0xFF    


#define WINDOW_SIZE                     10      
#define FILTER_SIZE                     5       


#define SVM_THRESHOLD_HIGH              1.2f    
#define CV_THRESHOLD                    0.20f   
#define OMEGA_THRESHOLD                 150.0f  


#define FALL_CONFIRM_COUNT              2       


#define FALL_DETECTION_DEBUG            1       


typedef struct {
    int16_t acc_x;     
    int16_t acc_y;     
    int16_t acc_z;     
    int16_t gyro_x;    
    int16_t gyro_y;    
    int16_t gyro_z;    
} imu660ra_data_t;


typedef struct {
    float acc_x;       
    float acc_y;       
    float acc_z;       
    float gyro_x;      
    float gyro_y;      
    float gyro_z;      
    float svm;         
    float omega;       
} filtered_imu_data_t;


typedef enum {
    FALL_STATE_NORMAL = 0,      
    FALL_STATE_POTENTIAL,       
    FALL_STATE_CONFIRMED        
} fall_detection_state_t;


typedef struct {
    float svm_window[WINDOW_SIZE];              
    float omega_window[WINDOW_SIZE];            
    float acc_x_filter[FILTER_SIZE];           
    float acc_y_filter[FILTER_SIZE];           
    float acc_z_filter[FILTER_SIZE];           
    int window_index;                          
    int filter_index;                          
    int fall_confirm_count;                    
    fall_detection_state_t state;              
    bool is_window_full;                       
    bool is_filter_full;                       
} fall_detection_t;




uint32_t IMU660RA_Init(void);


uint32_t IMU660RA_GetAccData(imu660ra_data_t *data);


uint32_t IMU660RA_GetGyroData(imu660ra_data_t *data);


uint32_t IMU660RA_GetAllData(imu660ra_data_t *data);


float IMU660RA_AccTransition(int16_t acc_value);


float IMU660RA_GyroTransition(int16_t gyro_value);


uint8_t IMU660RA_SelfCheck(void);




void FallDetection_Init(fall_detection_t *fall_det);


bool FallDetection_ProcessData(fall_detection_t *fall_det, 
                              const imu660ra_data_t *raw_data,
                              filtered_imu_data_t *filtered_data);


void FallDetection_MovingAverageFilter(fall_detection_t *fall_det,
                                      float acc_x, float acc_y, float acc_z,
                                      float *filtered_x, float *filtered_y, float *filtered_z);


float FallDetection_CalculateSVM(float acc_x, float acc_y, float acc_z);


float FallDetection_CalculateOmega(float gyro_x, float gyro_y, float gyro_z);


float FallDetection_CalculateCV(const float *data, int size);


bool FallDetection_DetectFall(fall_detection_t *fall_det, float current_svm, float current_omega);


#define hal_imu660ra_init()             IMU660RA_Init()
#define hal_imu660ra_get_data(data)     IMU660RA_GetAllData(data)
#define hal_imu660ra_acc_transition(val) IMU660RA_AccTransition(val)
#define hal_imu660ra_gyro_transition(val) IMU660RA_GyroTransition(val)

#endif  