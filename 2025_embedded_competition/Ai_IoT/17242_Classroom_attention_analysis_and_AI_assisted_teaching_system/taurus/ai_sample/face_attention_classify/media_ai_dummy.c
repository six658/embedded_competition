#include "sample_media_ai.h"

HI_S32 MediaAiInit(void)
{
    // TODO: integrate real media pipeline if needed
    return HI_SUCCESS;
}

HI_VOID MediaAiDeinit(void)
{
    return;
}

HI_S32 MediaAiGetFrame(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)srcFrm;
    (void)dstFrm;
    return HI_FAILURE; // not implemented
}

HI_S32 MediaAiReleaseFrame(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)srcFrm;
    (void)dstFrm;
    return HI_SUCCESS;
} 