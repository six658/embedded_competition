#ifndef SAMPLE_SVP_MAIN_H
#define SAMPLE_SVP_MAIN_H
//#include "opencv2/core/core.hpp"
//#include "opencv2/imgcodecs.hpp"
//#include "opencv2/highgui/highgui.hpp"
//#include "opencv2/imgproc/imgproc.hpp"
//using namespace cv;
//using namespace cv;
//using namespace std;
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */
typedef struct _tag__stFaceRect{
    int top;
    int bottom;
    int left;
    int right;
    float points_x[5];
    float points_y[5];
} stFaceRect;

struct anchor_win {
    float x_ctr;
    float y_ctr;
    float w;
    float h;
};

struct anchor_box {
    float x1;
    float y1;
    float x2;
    float y2;
};

struct FacePts {
    float x[5];
    float y[5];
};

struct FaceDetectInfo {
    float score;
    struct anchor_box rect;
    struct FacePts pts;
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* SAMPLE_SVP_MAIN_H */
