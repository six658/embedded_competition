

#ifndef UWB_RECEIVER_H
#define UWB_RECEIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "common_def.h"
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 




typedef struct {
    char a16[8];        
    int R;              
    int T;              
    int D;              
    int P;              
    int Xcm;            
    int Ycm;            
    int O;              
    int V;              
    int X;              
    int Y;              
    int Z;              
} uwb_twr_data_t;


typedef struct {
    uwb_twr_data_t twr; 
    bool valid;         
} uwb_data_t;


typedef void (*uwb_data_callback_t)(const uwb_data_t *uwb_data);


errcode_t uwb_receiver_init(void);


void uwb_receiver_deinit(void);


errcode_t uwb_receiver_register_callback(uwb_data_callback_t callback);


bool uwb_receiver_is_initialized(void);


errcode_t uwb_set_module_state(bool enable_ranging);



#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  