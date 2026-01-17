#ifndef Enhance_TASK_H
#define Enhance_TASK_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

typedef enum hiMODEL_OUT_DEVICE_E {
    MODEL_OUT_MIPI,
    MODEL_OUT_RTSP,
} MODEL_OUT_DEVICE_E;

int EnhanceThreadStart();
int EnhanceThreadStop();
int PrePostProcessThreadStart();
int PrePostProcessThreadStop();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* End of #ifndef Enhance_TASK_H */
