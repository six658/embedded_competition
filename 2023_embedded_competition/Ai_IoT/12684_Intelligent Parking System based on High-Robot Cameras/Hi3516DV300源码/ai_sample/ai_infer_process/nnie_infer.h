#ifndef NNIE_INFER_H
#define NNIE_INFER_H

#include <stdint.h>
#include "sample_comm_nnie.h"
#include "Tensor.h"

#if __cplusplus
extern "C" {
#endif

HI_S32 NNIE_Load_Model(const char *model_path, SAMPLE_SVP_NNIE_MODEL_S *pstModel);

HI_S32 NNIE_Unload_Model(SAMPLE_SVP_NNIE_MODEL_S *pstModel);

HI_S32 NNIE_Param_Init(SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_MODEL_S *pstModel);

HI_S32 NNIE_Param_Deinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam);

HI_S32 NNIE_FillData(const unsigned char *data,SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx);

HI_S32 NNIE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S* pstInputDataIdx,SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S* pstProcSegIdx,HI_BOOL bInstant);

HI_S32 NNIE_Get_Result(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, Tensor output_tensors[5]);

HI_S32 SAMPLE_SVP_NNIE_Forward(const unsigned char *data,SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel,SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,Tensor output_tensors[5]);

#ifdef __cplusplus
}
#endif

#endif
