#ifndef Enhance_SWITCH_H
#define Enhance_SWITCH_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#define MSG(args...) printf(args)

typedef enum {
    EAGE_0 = 0,
    EAGE_1,
    EAGE_2,
    EAGE_3
} GPioEage;

typedef enum {
    SWITCH_1 = 1,
    SWITCH_2
} SwitchID;

int InitSwitch();
int GetPressedSwitch();
int DeinitSwitch();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif
