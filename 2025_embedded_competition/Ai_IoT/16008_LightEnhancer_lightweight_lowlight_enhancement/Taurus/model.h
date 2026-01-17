#ifndef Enhance_MODEL_H
#define Enhance_MODEL_H

#include "ive_img.h"

#ifdef __cplusplus
extern "C" {
#endif

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#define WITH_PUS 0    // pixel unshuffle flag
#define FUSION_NUM            5     // the number of images for fusion that can reduce the noise
#define MODEL_FILE_Enhance    "./Enhance_inst" TOSTRING(FUSION_NUM) "_" TOSTRING(WITH_PUS) ".wk"

typedef struct ai_result {
    IVE_IMAGE_S rgbResult;
    IVE_IMAGE_S yuvResult;
    HI_U64 u64PUSPhyAddr; 
    void *pvPUSVirAddr;
} AI_RESULT_S;


HI_S32 LoadModel();
HI_S32 UnloadModel();
HI_S32 InitNNIE();
HI_S32 DeinitNNIE();
HI_S32 InitAIResultStorage();
HI_S32 DeinitAIResultStorage();
HI_S32 PrintModelInfo();
HI_S32 PrintNNIEInfo();
HI_S32 FillNNIEByImg(const IVE_IMAGE_S* pImg, uint8_t u8NumImg);
HI_S32 FetchImgResult(HI_BOOL withPUS);
HI_S32 NNIEForward(HI_BOOL bInstant);
HI_S32 ComputeOnImg(const IVE_IMAGE_S *pImg, uint8_t u8NumImg);
HI_S32 PixelUnshuffle(uint8_t* pImg, uint8_t* pResult);

#ifdef __cplusplus
}
#endif
#endif
