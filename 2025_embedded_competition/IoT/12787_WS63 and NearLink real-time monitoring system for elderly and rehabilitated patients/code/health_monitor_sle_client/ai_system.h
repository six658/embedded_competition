

#ifndef AI_SYSTEM_H
#define AI_SYSTEM_H

#include <stdint.h>
#include "sle_client.h"
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


#define AI_SYSTEM_TASK_PRIO 25
#define AI_SYSTEM_STACK_SIZE 0x2000


#define MAX_FEATURE_DIM 10


#define STATIC_BASELINE_SAMPLES 3  


typedef enum {
    PATIENT_TYPE_NORMAL = 0,    
    PATIENT_TYPE_ELDERLY = 1,   
    PATIENT_TYPE_ATHLETE = 2,   
    PATIENT_TYPE_CHILD = 3,     
    PATIENT_TYPE_MAX
} patient_type_t;


typedef enum {
    AI_STATE_IDLE = 0,        
    AI_STATE_PROCESSING = 1,  
    AI_STATE_EMERGENCY = 2,   
    AI_STATE_ERROR = 3,       
} ai_system_state_t;


typedef enum {
    HEALTH_STATUS_NORMAL = 0,     
    HEALTH_STATUS_ATTENTION = 1,  
    HEALTH_STATUS_WARNING = 2,    
    HEALTH_STATUS_CRITICAL = 3,   
} health_status_t;


typedef enum {
    FALL_NORMAL = 0,      
    FALL_SUSPECTED = 1,   
    FALL_CONFIRMED = 2    
} fall_status_t;


typedef struct {
    health_status_t overall_status;    
    health_status_t heart_status;      
    health_status_t blood_status;      
    health_status_t fall_status;       
    uint8_t confidence;                
    uint32_t timestamp;                
} health_assessment_t;


typedef struct {
    uint8_t heart_rate;               
    uint8_t spo2;                     
    uint8_t systolic;                 
    uint8_t diastolic;                
    bool is_initialized;              
    patient_type_t patient_type;      
} static_baseline_t;


typedef struct {
    float values[MAX_FEATURE_DIM];     
    uint8_t dim;                       
} feature_vector_t;


errcode_t ai_system_init(void);


errcode_t ai_system_process_health_data(health_data_t *health_data);


errcode_t ai_system_process_extended_data(extended_health_data_t *ext_data);


errcode_t ai_system_get_assessment(health_assessment_t *result);


ai_system_state_t ai_system_get_state(void);


errcode_t ai_system_get_baseline(static_baseline_t *baseline);


errcode_t ai_system_set_patient_type(patient_type_t type);


patient_type_t ai_system_get_patient_type(void);


void ai_handle_emergency(fall_status_t status);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  