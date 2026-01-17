#ifndef Enhance_NNIE_H
#define Enhance_NNIE_H

#include <sys/time.h>
#include "hi_comm_svp.h"
#include "hi_nnie.h"
#include "mpi_nnie.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */
/* 16Byte align */
#define SAMPLE_SVP_NNIE_ALIGN_16                16
#define SAMPLE_SVP_NNIE_ALIGN16(u32Num) \
    (((u32Num) + (SAMPLE_SVP_NNIE_ALIGN_16 - 1)) / (SAMPLE_SVP_NNIE_ALIGN_16) * (SAMPLE_SVP_NNIE_ALIGN_16))
/* 32Byte align */
#define SAMPLE_SVP_NNIE_ALIGN_32                32
#define SAMPLE_SVP_NNIE_ALIGN32(u32Num) \
    (((u32Num) + (SAMPLE_SVP_NNIE_ALIGN_32 - 1)) / (SAMPLE_SVP_NNIE_ALIGN_32) * (SAMPLE_SVP_NNIE_ALIGN_32))

#define SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(Type, Addr) (Type *)(HI_UINTPTR_T)(Addr)
#define SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(Type, Addr) ((Type)(HI_UINTPTR_T)(Addr))

#define SAMPLE_SVP_COORDI_NUM                   4 /* num of coordinates */
#define SAMPLE_SVP_PROPOSAL_WIDTH               6 /* the width of each proposal array */
#define SAMPLE_SVP_QUANT_BASE                   4096 /* the basic quantity */
#define SAMPLE_SVP_NNIE_MAX_SOFTWARE_MEM_NUM    4
#define SAMPLE_SVP_NNIE_SEGMENT_NUM             2
#define SAMPLE_SVP_NNIE_EACH_SEG_STEP_ADDR_NUM  2
#define SAMPLE_SVP_NNIE_MAX_CLASS_NUM           30
#define SAMPLE_SVP_NNIE_MAX_ROI_NUM_OF_CLASS    50
#define SAMPLE_SVP_NNIE_REPORT_NAME_LENGTH      64
#define SAMPLE_SVP_NNIE_MAX_MEM                 0xFFFFFFFF

typedef struct hiSAMPLE_SVP_NNIE_MODEL_S {
    SVP_NNIE_MODEL_S stModel;
    SVP_MEM_INFO_S stModelBuf; // store Model file
} SAMPLE_SVP_NNIE_MODEL_S;

/* each seg input and output memory */
typedef struct hiSAMPLE_SVP_NNIE_SEG_DATA_S {
    SVP_SRC_BLOB_S astSrc[SVP_NNIE_MAX_INPUT_NUM];
    SVP_DST_BLOB_S astDst[SVP_NNIE_MAX_OUTPUT_NUM];
} SAMPLE_SVP_NNIE_SEG_DATA_S;

/* each seg input and output data memory size */
typedef struct hiSAMPLE_SVP_NNIE_BLOB_SIZE_S {
    HI_U32 au32SrcSize[SVP_NNIE_MAX_INPUT_NUM];
    HI_U32 au32DstSize[SVP_NNIE_MAX_OUTPUT_NUM];
} SAMPLE_SVP_NNIE_BLOB_SIZE_S;

/* NNIE Execution parameters */
typedef struct hiSAMPLE_SVP_NNIE_PARAM_S {
    SVP_NNIE_MODEL_S *pstModel;
    HI_U32 u32TmpBufSize;
    HI_U32 au32TaskBufSize[SVP_NNIE_MAX_NET_SEG_NUM];
    SVP_MEM_INFO_S stTaskBuf;
    SVP_MEM_INFO_S stTmpBuf;
    SVP_MEM_INFO_S stStepBuf; // store Lstm step info
    SAMPLE_SVP_NNIE_SEG_DATA_S astSegData[SVP_NNIE_MAX_NET_SEG_NUM]; // each seg's input and output blob
    SVP_NNIE_FORWARD_CTRL_S astForwardCtrl[SVP_NNIE_MAX_NET_SEG_NUM];
    SVP_NNIE_FORWARD_WITHBBOX_CTRL_S astForwardWithBboxCtrl[SVP_NNIE_MAX_NET_SEG_NUM];
    HI_U64 u64PhyAddr; 
    void *pvVirAddr;
    HI_U32 u32DstBlobSize;
    HI_U32 u32TotalSize;
} SAMPLE_SVP_NNIE_PARAM_S;

typedef enum hiSAMPLE_SVP_NNIE_NET_TYPE_E {
    SAMPLE_SVP_NNIE_ALEXNET_FASTER_RCNN = 0x0, /* FasterRcnn Alexnet */
    SAMPLE_SVP_NNIE_VGG16_FASTER_RCNN = 0x1,   /* FasterRcnn Vgg16 */
    SAMPLE_SVP_NNIE_PVANET_FASTER_RCNN = 0x2,  /* pavenet fasterRcnn */
    SAMPLE_SVP_NNIE_NET_TYPE_BUTT
} SAMPLE_SVP_NNIE_NET_TYPE_E;

/* NNIE configuration parameter */
typedef struct hiSAMPLE_SVP_NNIE_CFG_S {
    const HI_CHAR *pszPic;
    HI_U32 u32MaxInputNum;
    HI_U32 u32MaxRoiNum;
    // virtual addr of LSTM's or RNN's step buffer
    HI_U64 au64StepVirAddr[SAMPLE_SVP_NNIE_EACH_SEG_STEP_ADDR_NUM * SVP_NNIE_MAX_NET_SEG_NUM];
    SVP_NNIE_ID_E aenNnieCoreId[SVP_NNIE_MAX_NET_SEG_NUM];
} SAMPLE_SVP_NNIE_CFG_S;

HI_S32 SAMPLE_COMM_SVP_NNIE_ParamDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam);

HI_S32 SAMPLE_COMM_SVP_NNIE_ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam);

HI_S32 SAMPLE_COMM_SVP_NNIE_UnloadModel(SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel);

HI_S32 SAMPLE_COMM_SVP_NNIE_LoadModel(const HI_CHAR *pszModelFile, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* __Enhance_NNIE_H__ */
