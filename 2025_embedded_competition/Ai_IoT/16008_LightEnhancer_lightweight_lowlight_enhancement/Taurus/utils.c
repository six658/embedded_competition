#include "hi_debug.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/*
 * 将整数放大到给定的倍数范围
 * Amplify the integer to the given multiple range
 */
int IntZoomTo(int n, double rate, double rateMin, double rateMax)
{
    HI_ASSERT(rateMin < 1 && rateMax > 1);
    int ret;

    if (!rateMin) {
        HI_ASSERT(rateMin);
        return n;
    } else {
        if (rate > rateMax) {
            ret = n * (int)rateMax;
        } else if (rate < rateMin) {
            ret = n / (int)(1 / rateMin);
        } else {
            ret = (int)(n * rate);
        }
        return ret < 1 ? 1 : ret;
    }
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
