#ifndef __NNIE_FACE_DETECTION_PARAMS_H__
#define __NNIE_FACE_DETECTION_PARAMS_H__

#include <stdbool.h>
#include "hi_type.h"
#include "hi_comm_svp.h"
#include "hi_comm_vo.h"
#include "mpi_vo.h"
#include "sample_comm_nnie.h"
#include "../sample_nnie_software/sample_svp_nnie_software.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

/* NNIE quantization base value */
#define SAMPLE_SVP_NNIE_QUANT_BASE 4096

/* NNIE coordinate number */
#define SAMPLE_SVP_NNIE_COORDI_NUM 4

/* NNIE常量定义 */
#define SAMPLE_SVP_NNIE_MAX_BOX_NUM 300
#define SAMPLE_SVP_NNIE_YOLOV3_CLASS_NUM 1

/* MPI函数声明 */
HI_S32 HI_MPI_VO_SetPubAttr(VO_DEV VoDev, const VO_PUB_ATTR_S *pstPubAttr);
HI_S32 HI_MPI_VO_Enable(VO_DEV VoDev);
HI_S32 HI_MPI_VO_Disable(VO_DEV VoDev);
HI_S32 HI_MPI_VO_SetDevFrameRate(VO_DEV VoDev, HI_U32 u32Framerate);
HI_S32 HI_MPI_VO_SetUserIntfSyncInfo(VO_DEV VoDev, VO_USER_INTFSYNC_INFO_S *pstUserInfo);

/* NNIE函数声明 */
HI_S32 SAMPLE_SVP_NNIE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SVP_SRC_BLOB_S astSrcBlob[], SVP_DST_BLOB_S astDstBlob[],
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx);

HI_S32 SAMPLE_SVP_NNIE_Yolov3_GetResult(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam);

/* SVP内存管理函数声明 */
HI_S32 SAMPLE_COMM_SVP_FreeCached(const HI_CHAR *pstMmzName, HI_U64 *pu64PhyAddr);
HI_S32 SAMPLE_COMM_SVP_UnMapCached(SVP_MEM_INFO_S *pstMemInfo, void *pVirAddr, HI_U32 u32Size);

/* 其他函数声明 */
HI_S32 LocalFrmToRgbImg(IVE_IMAGE_S *pstSrc, IVE_IMAGE_S *pstDst);

void SAMPLE_COMM_SVP_Free(HI_U64 u64PhyAddr, void *pVirAddr);

/* 配置相关函数声明 */
HI_S32 ConfBaseInit(const char* configFile);
HI_BOOL GetCfgBool(const char* key, HI_BOOL defVal);
void ConfBaseExt(void);

/* 手势分类相关函数声明 */
HI_S32 HandClassifyAiProcess(VIDEO_FRAME_INFO_S* frm, VO_LAYER voLayer, VO_CHN voChn);
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model);

/* NNIE图像处理函数声明 */
HI_S32 FillNnieByImg(void *self, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    HI_U32 u32BboxNum, HI_U32 u32ClassNum, IVE_IMAGE_S *pstImg);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __NNIE_FACE_DETECTION_PARAMS_H__ */ 