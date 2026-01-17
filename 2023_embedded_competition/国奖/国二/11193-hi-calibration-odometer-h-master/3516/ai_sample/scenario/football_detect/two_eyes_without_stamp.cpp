/******************************/
/*        python不翻转版本wsl滤波移植        */         //循环imwrite  编号++     ；时间戳
/******************************/

#include <opencv2/opencv.hpp>  
#include <iostream>  

#include "opencv2/imgcodecs/legacy/constants_c.h"
#include <opencv2/highgui/highgui_c.h>


#include "opencv2/ximgproc.hpp"
#include <sys/time.h>

#include"two_eyes.h"

using namespace std;
using namespace cv;
using namespace ximgproc;

/*
    双目参数
*/
//未翻转参数
Mat cameraMatrixL = (Mat_<double>(3, 3) << 517.616010492054,    0,  320.965244167034,
    0,  513.631011342882,  236.999740528253,
    0, 0, 1);
Mat distCoeffL = (Mat_<double>(5, 1) << -0.0544421918429389,   0.28967407426492,  0.00535661008159656, 0.00239628440993932,-0.454255380576539);

Mat cameraMatrixR = (Mat_<double>(3, 3) << 517.016185673035,   0,  343.589332338533,
    0,  513.211641748159,  233.774925002953,
    0, 0, 1);
Mat distCoeffR = (Mat_<double>(5, 1) << -0.050397043179118,  0.170763944341397,  0.00557527034126103, 0.00445166849240178,0.101597472148601);

Mat T = (Mat_<double>(3, 1) << -59.977926054323, 0.0307638705051354, -0.0733271440975601);//T平移向量
// Mat rec = (Mat_<double>(3, 1) << -0.00306, -0.03207, 0.00206);//rec旋转向量
Mat R = (Mat_<double>(3, 3) << 0.999997436760486,    -0.00078599698432229,  -0.00212336553573573,
    0.000792319345925396,    0.999995250906734,    0.0029783206732198,
    0.00212101450060728,   -0.00297999542266299,    0.999993310440009);//R 旋转矩阵

Rect validROIL;//图像校正之后，会对图像进行裁剪，这里的validROI就是指裁剪之后的区域  
Rect validROIR;
Mat R1, R2, P1, P2, Q;              //校正旋转矩阵R，投影矩阵P 重投影矩阵Q
Mat mapLx, mapLy, mapRx, mapRy;     //映射表  

/*
    IMX无畸变 参数
*/
Mat imx_camera_matrix = (Mat_<double>(3, 3) << 1223.53402167737,    0,  865.259698500853,
    0,  1223.71118690037,  703.455086837158,
    0, 0, 1);
Mat imx_distortion = (Mat_<double>(5, 1) << 0.1252007770089,   -0.222605837458846,  -0.0000269846386176463, 0.0000607700313925714,0.15636563163175);

Size imageSize = Size(640, 480);

struct timeval start_time, end_time;

/*****函数声明*****/
/*wls滤波*/
int wls_fil(Mat left_disp,Mat rectifyImageL, Mat right_disp);

/*****立体匹配*****/
enum { STEREO_BM = 0, STEREO_SGBM = 1, STEREO_HH = 2, STEREO_VAR = 3, STEREO_3WAY = 4 };
int preFilterCap = 15,minDisparity = 0,numDisparities=5*16;
int blockSize = 5, uniquenessRatio = 10, speckleWindowSize = 50;
int speckleRange = 1,disp12MaxDiff = 5;


// SGBM算法参数
Ptr<StereoSGBM> left_matcher = StereoSGBM::create();        //放循环外头去
Ptr<StereoMatcher> right_matcher;
void sgbm_init()
{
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

    right_matcher = cv::ximgproc::createRightMatcher(left_matcher);

    
}


/* 进行立体更正*/
void map_init()
{
    //# 进行立体更正
    stereoRectify(cameraMatrixL, distCoeffL, cameraMatrixR, distCoeffR, imageSize, R, T, R1, R2, P1, P2, Q, CALIB_ZERO_DISPARITY,
        0, imageSize, &validROIL, &validROIR);

    //# 计算更正map
    initUndistortRectifyMap(cameraMatrixL, distCoeffL, R1, P1, imageSize, CV_16SC2, mapLx, mapLy);
    initUndistortRectifyMap(cameraMatrixR, distCoeffR, R2, P2, imageSize, CV_16SC2, mapRx, mapRy);
}





Mat  grayImageL;
Mat  grayImageR;
Mat rectifyImageL, rectifyImageR;
 //打开摄像头
VideoCapture cam(0); 
int open_cam()
{
    if (!cam.isOpened()){
        cout << "cam open failed!" << endl;
        getchar();
        return -1;
    }
    cout << "cam open success!" << endl;
    cam.set(CAP_PROP_FRAME_WIDTH,1280);
    cam.set(CAP_PROP_FRAME_HEIGHT,480);
    cam.set(CAP_PROP_FOURCC ,VideoWriter::fourcc('M', 'J', 'P', 'G'));
    return 1;
}

/*
    计时函数 flag = 0 重新计时，flag = 1 计算开始至今的时间
*/
void record_time(int flag)
{
    if (0 == flag)    
    {
        gettimeofday( &start_time, NULL );
        return;
    }
    else if (1 == flag)
    {
        gettimeofday( &end_time, NULL );
        double time_s =  end_time.tv_sec - start_time.tv_sec + 0.000001*( end_time.tv_usec - start_time.tv_usec);
        printf("use time: %f ms\n", time_s);
        return;
    }
    printf("errrrr  flag \n");
    return;
    
}

Mat img_raw;
Mat left_img , right_img;
int read_img()
{
    map_init();
    sgbm_init();
    record_time(0);
    for (int i = 0; i<8;i++)    cam.read(img_raw);      // 多次读帧
    if (img_raw.empty()) return -1; 
    //printf("finish to read img!\n");
    //record_time(1);
    //record_time(0);
    right_img = img_raw(Range(0,480), Range(0,640));
    left_img = img_raw(Range(0,480), Range(640,1280));
    flip(right_img, right_img, -1);
    flip(left_img , left_img , -1);
    cvtColor(left_img, grayImageL, COLOR_BGR2GRAY);
    cvtColor(right_img, grayImageR, COLOR_BGR2GRAY);

    //printf("finish to COLOR_BGR2GRAY!\n");
    //record_time(1);
    //record_time(0);
     /*
        经过remap之后，左右相机的图像已经共面并且行对准了
    */
    remap(grayImageL, rectifyImageL, mapLx, mapLy, INTER_LINEAR);
    remap(grayImageR, rectifyImageR, mapRx, mapRy, INTER_LINEAR);

    //printf("finish to remap!\n");
    //record_time(1);
    
    return 1;
}



/* 计算全视差图*/
Mat left_disp,right_disp;
Mat filtered_disp;
int calcu_img_full()
{
    read_img();         //左右视图读取 校正
    // 计算深度图
    record_time(0);
    left_matcher->compute(rectifyImageL, rectifyImageR, left_disp);
    right_matcher->compute(rectifyImageR, rectifyImageL, right_disp);

    printf("finish to compute!\n");
    record_time(1);

    wls_fil(left_disp,rectifyImageL,right_disp);         //视差图滤波
    return 1;
}

/*裁剪图像*/
Mat crop_left,crop_right;
int crop_save = -1;
int crop_img(int x_min,int y_min,int x_max,int y_max)
{
    crop_save = 1;
    crop_left = Mat(rectifyImageL,Rect(x_min,y_min,x_max - x_min,y_max -y_min));
    crop_right = Mat(rectifyImageR,Rect(x_min,y_min,x_max - x_min,y_max -y_min));
    return 0;
}

/* 计算部分视差图*/
Mat pop_crop_img = Mat::zeros(480,640,CV_16SC1);
int calcu_img_part(int x_min,int y_min,int x_max,int y_max)
{
    
    read_img();         //左右视图读取 校正
    crop_img(x_min,y_min,x_max,y_max);
    // 计算深度图
    record_time(0);
    left_matcher->compute(crop_left, crop_right, left_disp);
    right_matcher->compute(crop_right, crop_left, right_disp);

    printf("finish to compute!\n");
    record_time(1);

    wls_fil(left_disp,crop_left,right_disp);      //视差图滤波
    cout << "type = " << filtered_disp.type() << endl;
    cv::Rect roi_rect = cv::Rect(Rect(x_min + 80, y_min,x_max - x_min-80,y_max- y_min));
    filtered_disp = Mat(filtered_disp,Rect(80,0,x_max - x_min-80,y_max -y_min));
    filtered_disp.copyTo(pop_crop_img(roi_rect));
    filtered_disp = pop_crop_img;

    return 1;
}



/*wls滤波*/

int wls_fil(Mat left_disp,Mat rectifyImageL, Mat right_disp)
{   
    record_time(0);
    //RightMatcher 初始化
    double lmbda = 8000.;
    double sigma = 1.5;
    auto wls_filter = cv::ximgproc::createDisparityWLSFilter(left_matcher);
    wls_filter->setLambda(lmbda);
    wls_filter->setSigmaColor(sigma);

    //不确定参数位置对不对。  这里得到滤波后的深度图了
    wls_filter->filter(left_disp, rectifyImageL, filtered_disp,right_disp);

    printf("finish to filter!\n");
    record_time(1);
    return 1;
}

//x为横向坐标，y为纵向坐标
void get_threeD(int x,int y,double *cx,double *cy,double *cz)
{
    Mat threeD_img = Mat(480,640,CV_32FC3);
    filtered_disp.setTo(0, filtered_disp < 0); 
    reprojectImageTo3D(filtered_disp,threeD_img,Q);
    threeD_img = threeD_img *16;
    printf("position of (u,v) is ( %f , %f , %f)\n",threeD_img.at<cv::Vec3f>(y, x)[0],threeD_img.at<cv::Vec3f>(y, x)[1],threeD_img.at<cv::Vec3f>(y, x)[2]);
    *cx = threeD_img.at<cv::Vec3f>(y, x)[0];
    *cy = threeD_img.at<cv::Vec3f>(y, x)[1];
    *cz = threeD_img.at<cv::Vec3f>(y, x)[2];
}

int save_img(int i)
{
    Mat norm_disp;  //归一化处理
    Mat color_disp;     //转彩色图

    filtered_disp.setTo(0, filtered_disp < 0);     //这句没看懂作用，，别的代码里加的  说不准能解决python代码的问题
    cv::normalize(filtered_disp, norm_disp, 0, 255, NORM_MINMAX, CV_8U);
 
    cv::applyColorMap(norm_disp, color_disp,cv::COLORMAP_JET);

    imwrite("left_img"+ to_string(i)+".jpg",rectifyImageL);
    imwrite("right_img"+ to_string(i)+".jpg",rectifyImageR);
    imwrite("color_disp"+ to_string(i)+".jpg",color_disp);

    if (1 == crop_save)
    {
        imwrite("crop_left"+ to_string(i)+".jpg",crop_left);
        imwrite("crop_right"+ to_string(i)+".jpg",crop_right);
        crop_save = -1;
    }

    return 1;
}

/*
    这一部分重写了，输入为未校正的5M镜头图像的坐标Xi,Yi，需要用undistortPoints()校正坐标Xir,Yir
    然后将Xir,Yir按粗略公式：
    Xl = -39 + 0.416 * Xi
    Yl = -61 + 0.443 * Yi
    转换到left图像坐标，从而裁剪
    输入图像size 1920*1440      有效范围 （300~1630）*（150~1220）
*/
int detect_start_sig(int num,int *x_min,int *y_min,int *x_max,int *y_max,double *cx,double *cy,double *cz)
{
    if (num <= 0) return 0;
    
    pop_crop_img = Mat::zeros(480,640,CV_16SC1);
    static int img_id =-1;
    vector<Point2f> point_list;
    vector<Point2f> out_list;
    Point2f point_min,point_max ;
    for (int i = 0;i < num;i++)
    {
        point_min.x = x_min[i];
        point_min.y = y_min[i];
        point_max.x = x_max[i];
        point_max.y = y_max[i];
        point_list.push_back(point_min);
        point_list.push_back(point_max);


        img_id++;
        printf("start to deal with pic %d  \n",img_id);
        if (x_min[i] <0 or y_min[i] <0)   return -1;
        if ( x_min[i] <300 ) 
        {
            printf("This target OVER LEFT !!\n ");
            cx++;
            cy++;
            cz++;
            continue;
        }
        else if ( x_max[i] > 1630 ) 
        {
            printf("This target OVER RIGHT !! \n ");
            cx++;
            cy++;
            cz++;
            continue;
        }
        if ( y_min[i] <150 ) 
        {
            printf("This target OVER TOP !!\n ");
            cx++;
            cy++;
            cz++;
            continue;
        }
        else if ( y_max[i] > 1220)  
        {
            printf("This target OVER baseline !!\n ");
            cx++;
            cy++;
            cz++;
            continue;
        }


        /*
            imx坐标校正
        */


        undistortPoints(point_list,out_list,imx_camera_matrix,imx_distortion,Mat(),imx_camera_matrix);
        int u_min = (int)(-39 + 0.416 * out_list[0].x )-80;
        int u_max = (int)(-39 + 0.416 * out_list[1].x);
        int v_min = (int)(-61 + 0.443 * out_list[0].y);
        int v_max = (int)(-61 + 0.443 * out_list[1].y);

        point_list.clear();
        out_list.clear();
        printf("u_min = %d ,u_max = %d ,v_min = %d ,v_max = %d \n",u_min,u_max,v_min,v_max);

        
        calcu_img_part(u_min,v_min,u_max,v_max);
        get_threeD((int)((u_min + u_max + 80)/2),(int)((v_min + v_max)/2),cx,cy,cz);
        cx++;
        cy++;
        cz++;
        save_img(img_id);
    }
    
    

    return 1;

}
/*
int main()
{
    double a,b,c;
    open_cam();
    calcu_img_full();
    get_threeD(321,240,&a,&b,&c);
    printf("x = %f,y = %f,z = %f",a,b,c);
    save_img(1);
    calcu_img_part(0,0,320,480);
    get_threeD(321,240,&a,&b,&c);
    printf("x = %f,y = %f,z = %f",a,b,c);
    save_img(2);
    getchar();
}

*/