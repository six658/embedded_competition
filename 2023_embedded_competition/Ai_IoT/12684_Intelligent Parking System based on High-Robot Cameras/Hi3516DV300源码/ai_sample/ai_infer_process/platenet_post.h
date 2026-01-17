#ifndef __PLATENET_POST_H__
#define __PLATENET_POST_H__

#include <iostream>
#include <sys/time.h>
#include <vector>
#include <algorithm>
#include <opencv2/opencv.hpp>
#include "Tensor.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

void platenet_get_result(Tensor feature, std::vector<int>& result);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif
