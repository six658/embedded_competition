

#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H

#include <stdint.h>
#include <stdbool.h>
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


#define MAX_SLE_CONNECTIONS 8     
#define INVALID_CONN_ID 0xFFFF    
#define INVALID_DEVICE_ID 0xFF    


typedef enum {
    CONN_STATE_DISCONNECTED = 0,  
    CONN_STATE_CONNECTING = 1,    
    CONN_STATE_CONNECTED = 2,     
    CONN_STATE_SUBSCRIBING = 3,   
    CONN_STATE_SUBSCRIBED = 4,    
    CONN_STATE_ERROR = 5,         
} connection_state_t;


typedef enum {
    DEVICE_TYPE_UNKNOWN = 0,      
    DEVICE_TYPE_HEALTH_SERVER = 1, 
    DEVICE_TYPE_VEST_SERVER = 2,   
    DEVICE_TYPE_UWB_SERVER = 3,    
} device_type_t;


#define HEALTH_DATA 0x01


#define UWB_DATA 0x02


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
    uint16_t distance;     
    int16_t x_coord;       
    int16_t y_coord;       
    int16_t angle;         
    uint8_t footer;        
} sle_uwb_data_t;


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


typedef struct {
    uint16_t conn_id;                    
    uint8_t device_id;                   
    connection_state_t state;            
    device_type_t device_type;           
    uint8_t device_addr[6];              
    uint16_t service_handle;             
    uint16_t char_handle;                
    uint32_t last_data_time;             
    health_data_t last_health_data;      
    extended_health_data_t last_ext_data; 
    sle_uwb_data_t last_uwb_data;         
    bool has_valid_data;                 
    bool has_valid_uwb_data;             
} connection_info_t;


errcode_t sle_client_init(void);


errcode_t sle_client_start_scanning(void);


bool sle_client_is_connected(void);


uint8_t sle_client_get_connected_count(void);


uint16_t sle_client_get_conn_id_by_device(uint8_t device_id);


uint8_t sle_client_get_device_id_by_conn(uint16_t conn_id);


connection_info_t* sle_client_get_connection_info(uint8_t device_id);


errcode_t sle_client_get_health_data(uint8_t device_id, health_data_t *health_data);


errcode_t sle_client_send_data(uint8_t device_id, uint8_t *data, uint16_t length);


errcode_t sle_client_disconnect_device(uint8_t device_id);


void sle_client_disconnect_all(void);


void sle_client_get_statistics(uint8_t *connected_count, uint32_t *total_data_received);


extern void health_data_update_callback_multi(uint8_t device_id, health_data_t *data);
extern void health_data_update_callback(health_data_t *data);
extern void uwb_data_update_callback_multi(uint8_t device_id, sle_uwb_data_t *data);
extern void uwb_data_update_callback(sle_uwb_data_t *data);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  