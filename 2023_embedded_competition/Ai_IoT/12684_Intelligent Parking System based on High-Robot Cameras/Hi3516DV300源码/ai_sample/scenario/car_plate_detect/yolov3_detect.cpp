#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "ai_infer_process.h"
#include "yolov3_detect.h"

using namespace cv;
using namespace std;

extern AiPlugLib g_workPlug_yolo;

HI_S32 yolov3_detect::Yolo3DetectLoadModel(const char* model_path)
{
    HI_S32 ret;
    ai_infer_pro ai_infer;
    ret = ai_infer.Yolo3Create(model_path);
    SAMPLE_PRT("Yolo3DetectLoad ret:%d\n", ret);

    return ret;
}

HI_S32 yolov3_detect::Yolo3DetectUnloadModel(HI_VOID)
{
    ai_infer_pro ai_infer;
    ai_infer.Yolo3Destory();
    return 0;
}

HI_S32 yolov3_detect::Yolo3DetectCal(cv::Mat& src_image)
{
    Mat image = src_image.clone();
    resize(image, image, cv::Size(416, 416));
    ai_infer_pro ai_infer;

    int objNum;
    int ret = ai_infer.Yolo3CalImg(image);
    if (ret < 0) {
        SAMPLE_PRT("Detect Yolo3CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}
