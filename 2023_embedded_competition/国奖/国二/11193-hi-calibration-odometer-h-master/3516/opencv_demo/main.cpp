/******************************/
/*        python不翻转版本wsl滤波移植        */         //循环imwrite  编号++     ；时间戳
/******************************/

#include <opencv2/opencv.hpp>  
#include <iostream>  

#include "opencv2/imgcodecs/legacy/constants_c.h"
#include <opencv2/highgui/highgui_c.h>


#include "opencv2/ximgproc.hpp"

using namespace std;
using namespace cv;
using namespace ximgproc;

//未翻转参数
Mat cameraMatrixL = (Mat_<double>(3, 3) << 412.902096719605,    0,  315.792772554001,
    0,  411.246763420811,  249.19748375966,
    0, 0, 1);
Mat distCoeffL = (Mat_<double>(5, 1) << -0.0724462717978764,   0.339108323796344,  0.00296118811012653, 0.00171246372123523,-0.477268832216197);

Mat cameraMatrixR = (Mat_<double>(3, 3) << 412.400283059584,   0,  316.085986974189,
    0,  410.392628415337,  243.848964473727,
    0, 0, 1);
Mat distCoeffR = (Mat_<double>(5, 1) << -0.0566803292607884,  0.189983561122855,  0.00308568595575667, 0.000643550166246696,-0.187489998602473);

Mat T = (Mat_<double>(3, 1) << -104.020309885534, 0.102387553621069, -1.59725523931376);//T平移向量
// Mat rec = (Mat_<double>(3, 1) << -0.00306, -0.03207, 0.00206);//rec旋转向量
Mat R = (Mat_<double>(3, 3) << 0.99994520366796,    0.000131835910372184,  -0.010467677905531,
    -0.0000631753553992945,    0.999978485225967,    0.0065593516489999,
    0.0104683174539023,   -0.00655833092131709,    0.999923698401639);//R 旋转矩阵

Rect validROIL;//图像校正之后，会对图像进行裁剪，这里的validROI就是指裁剪之后的区域  
Rect validROIR;
Mat R1, R2, P1, P2, Q;              //校正旋转矩阵R，投影矩阵P 重投影矩阵Q
Mat mapLx, mapLy, mapRx, mapRy;     //映射表  

Size imageSize = Size(640, 480);

/*****立体匹配*****/
enum { STEREO_BM = 0, STEREO_SGBM = 1, STEREO_HH = 2, STEREO_VAR = 3, STEREO_3WAY = 4 };
int preFilterCap = 63,minDisparity = 128,numDisparities=128*2;
int blockSize = 5, uniquenessRatio = 15, speckleWindowSize = 0;
int speckleRange = 2,disp12MaxDiff = 1;
//int P1 = 8 * 3 * blockSize * blockSize,P2 = 32 * 3 * blockSize * blockSize;
/*
void stereo_match(int,void*)    //每一次调整滑条，就会在这里刷新一次匹配图   把bm改成sgbm就在这里改参数
{
    
	Mat imgDisparity16S = Mat(rgbImageL.rows, rgbImageL.cols, CV_16S);
	sgbm->compute(rgbImageL, rgbImageR, imgDisparity16S);
 
	//--Display it as a CV_8UC1 image：16位有符号转为8位无符号
	imgDisparity16S.convertTo(imgDisparity8U, CV_8U, 255 / (numDisparities*16.));

    reprojectImageTo3D(imgDisparity8U, xyz, Q, true); //在实际求距离时，ReprojectTo3D出来的X / W, Y / W, Z / W都要乘以16(也就是W除以16)，才能得到正确的三维坐标信息。
    xyz = xyz * 16;
    Mat fakecolor;
    applyColorMap(imgDisparity8U,fakecolor,COLORMAP_JET);
    imshow("disparity", fakecolor);
}
*/
Mat  grayImageL;
Mat  grayImageR;
Mat rectifyImageL, rectifyImageR;
int main()
{
    //# 进行立体更正
    stereoRectify(cameraMatrixL, distCoeffL, cameraMatrixR, distCoeffR, imageSize, R, T, R1, R2, P1, P2, Q, CALIB_ZERO_DISPARITY,
        0, imageSize, &validROIL, &validROIR);

    //# 计算更正map
    initUndistortRectifyMap(cameraMatrixL, distCoeffL, R1, P1, imageSize, CV_32FC1, mapLx, mapLy);
    initUndistortRectifyMap(cameraMatrixR, distCoeffR, R2, P2, imageSize, CV_32FC1, mapRx, mapRy);

    /*
    // 创建SGBM实例，并初始化参数
    int img_channels = 3;//rgbImageL.channels();  
	cv::Ptr<cv::StereoSGBM> sgbm = cv::StereoSGBM::create(0, 16, 3);
    sgbm->setPreFilterCap(preFilterCap);
    sgbm->setMinDisparity(minDisparity);
    sgbm->setNumDisparities(16*numDisparities);
    sgbm->setBlockSize(blockSize);
    sgbm->setUniquenessRatio(uniquenessRatio);
    sgbm->setSpeckleWindowSize(speckleWindowSize);
    sgbm->setSpeckleRange(speckleRange);
    sgbm->setDisp12MaxDiff(disp12MaxDiff);
    sgbm->setP1(8 * img_channels * blockSize*blockSize);
    sgbm->setP2(32 * img_channels * blockSize*blockSize);
 
	int alg = STEREO_HH;
	if (alg == STEREO_HH)
		sgbm->setMode(cv::StereoSGBM::MODE_HH);
	else if (alg == STEREO_SGBM)
		sgbm->setMode(cv::StereoSGBM::MODE_SGBM);
	else if (alg == STEREO_3WAY)
		sgbm->setMode(cv::StereoSGBM::MODE_SGBM_3WAY);

    */  
    //打开摄像头
    VideoCapture cam(0); 
    if (!cam.isOpened()){
        cout << "cam open failed!" << endl;
        getchar();
        return -1;
    }
    printf("cam open success!\n");
    cam.set(CAP_PROP_FRAME_WIDTH,1280);
    cam.set(CAP_PROP_FRAME_HEIGHT,480);
    cam.set(CAP_PROP_FOURCC ,VideoWriter::fourcc('M', 'J', 'P', 'G'));

    Mat img_raw;
    Mat left_img , right_img;
    //namedWindow("left");
    //namedWindow("right");
    //namedWindow("depth");
    //  开始循环
    for(;;){
        cam.read(img_raw); // 读帧
        if (img_raw.empty()) break; 
        printf("start to read img!\n");
        left_img = img_raw(Range(0,480), Range(0,640));
        right_img = img_raw(Range(0,480), Range(640,1280));
        cvtColor(left_img, grayImageL, COLOR_BGR2GRAY);
        cvtColor(right_img, grayImageR, COLOR_BGR2GRAY);

        printf("finish to COLOR_BGR2GRAY!\n");
         /*
        经过remap之后，左右相机的图像已经共面并且行对准了
        */
        remap(grayImageL, rectifyImageL, mapLx, mapLy, INTER_LINEAR);
        remap(grayImageR, rectifyImageR, mapRx, mapRy, INTER_LINEAR);

        printf("finish to remap!\n");

        // 这里根据滑动条读取新参数         还没添加
        Ptr<StereoSGBM> left_matcher = StereoSGBM::create();        //放循环外头去
        left_matcher->setMinDisparity(-minDisparity);
        left_matcher->setNumDisparities(numDisparities);
        left_matcher->setBlockSize(blockSize);
        left_matcher->setP1(8 * 3 * blockSize * blockSize);
        left_matcher->setP2(32 * 3 * blockSize * blockSize);
        left_matcher->setDisp12MaxDiff(disp12MaxDiff);
        left_matcher->setPreFilterCap(preFilterCap);
        left_matcher->setUniquenessRatio(uniquenessRatio);
        left_matcher->setSpeckleWindowSize(speckleWindowSize);
        left_matcher->setSpeckleRange(speckleRange);
        left_matcher->setMode(StereoSGBM::MODE_SGBM);

        Ptr<StereoMatcher> right_matcher = cv::ximgproc::createRightMatcher(left_matcher);
        // 计算深度图
        Mat left_disp,right_disp;
        left_matcher->compute(grayImageL, grayImageR, left_disp);
        right_matcher->compute(grayImageR, grayImageL, right_disp);

        printf("finish to compute!\n");

    
        
        //RightMatcher 初始化
        int lmbda = 8000;
        int sigma = 1.5;
        auto wls_filter = cv::ximgproc::createDisparityWLSFilter(left_matcher);
        wls_filter->setLambda(lmbda);
	    wls_filter->setSigmaColor(sigma);

        Mat filtered_disp;
        //不确定参数位置对不对。  这里得到滤波后的深度图了
        wls_filter->filter(left_disp, grayImageL, filtered_disp, grayImageR);
        
        //归一化处理
        Mat norm_disp;
        filtered_disp.setTo(0, filtered_disp < 0);     //这句没看懂作用，，别的代码里加的  说不准能解决python代码的问题
        cv::normalize(filtered_disp, norm_disp, 0, 255, NORM_MINMAX, CV_8U);

        //转彩色图
        Mat color_disp;
        cv::cvtColor(norm_disp, color_disp, cv::COLOR_GRAY2RGB);  

        ///cv::imshow("left", left_img);
        //cv::imshow("right", right_img);
	    //cv::imshow("depth", norm_disp);
        //if (waitKey(5) == 'q') break; // 键入q停止
        imwrite("left_img.jpg",left_img);
        imwrite("right_img.jpg",right_img);
        imwrite("color_disp.jpg",color_disp);

    }
}