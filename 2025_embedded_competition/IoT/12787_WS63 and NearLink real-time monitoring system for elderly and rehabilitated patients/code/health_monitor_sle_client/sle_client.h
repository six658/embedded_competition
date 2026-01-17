

#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H

#include <stdint.h>
#include "sle_ssap_client.h"
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


#define SLE_CLIENT_TASK_PRIO 24
#define SLE_CLIENT_STACK_SIZE 0x2000


#define HEALTH_DATA 0x01


typedef enum {
    FALL_STATE_NORMAL = 0,    
    FALL_STATE_POTENTIAL = 1, 
    FALL_STATE_CONFIRMED = 2, 
} fall_detection_state_t;


typedef struct {
    int16_t acc_x;         
    int16_t acc_y;         
    int16_t acc_z;         
    int16_t gyro_x;        // 陀螺仪X轴 (0.1°/s)
    int16_t gyro_y;        // 陀螺仪Y轴 (0.1°/s)
    int16_t gyro_z;        // 陀螺仪Z轴 (0.1°/s)
    uint16_t svm;          
    uint16_t omega;        // 角速度幅值 (0.1°/s)
    uint8_t fall_state;    
} imu_data_t;


typedef struct {
    uint8_t header;        
    uint8_t data_type;     
    uint8_t heart_rate;    
    uint8_t spo2;          
    uint8_t systolic;      
    uint8_t diastolic;     
    uint8_t footer;        
    fall_detection_state_t fall_status; 
} health_data_t;


typedef struct {
    uint8_t header;        
    uint8_t data_type;     
    uint8_t heart_rate;    
    uint8_t spo2;          
    uint8_t systolic;      
    uint8_t diastolic;     
    imu_data_t imu_data;   
    uint8_t footer;        
    bool has_imu_data;     
} extended_health_data_t;


errcode_t sle_client_init(void);


void sle_client_start_scan(void);


bool sle_client_is_connected(void);


uint16_t sle_client_get_conn_id(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  