#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "ai_infer_process.h"
#include "platenet_ocr.h"

#define PlateNet_IMAGE_WIDTH    168
#define PlateNet_IMAGE_HEIGHT   48

using namespace cv;
using namespace std;

extern AiPlugLib g_workPlug_platenet;

HI_S32 platenet_ocr::PlateNetLoadModel(const char* model_path)
{
    HI_S32 ret;
    ai_infer_pro ai_infer;
    ret = ai_infer.PlateNetCreate(model_path);
    SAMPLE_PRT("PlateNetLoadModel ret:%d\n", ret);

    return ret;
}

HI_S32 platenet_ocr::PlateNetUnloadModel(HI_VOID)
{
    ai_infer_pro ai_infer;
    ai_infer.PlateNetDestory();
    return 0;
}

HI_S32 platenet_ocr::PlateNetCal(cv::Mat& image, std::vector<int>& result)
{
    ai_infer_pro ai_infer;
    cv::Mat resize_img;

    cv::resize(image, resize_img, cv::Size(PlateNet_IMAGE_WIDTH, PlateNet_IMAGE_HEIGHT));
    int ret = ai_infer.PlateNetCalImg(resize_img, result);
    if (ret < 0) {
        SAMPLE_PRT("PlateNetCal FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    resize_img.release();
    return 0;
}
