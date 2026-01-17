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

#include <thread>
#include <unistd.h> //用里面的usleep()

#include "im948_CMD.h"
using namespace std;
using namespace cv;
using namespace ximgproc;

#define BallHight 250       //信标距离在IMU坐标系高度
#define IMU_Th_err 0.021    //IMU安装角度偏差1.2°
#define PI      3.1415926
/*
 * 带有时间戳的Mat结构体
 */
typedef struct Mat_Time {
    float time_stamp;
    Mat img;
} Mat_Time;

vector <Mat_Time> Mat_vector;


/*
    双目参数
*/
/*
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
*/
/* 10mm 更高精度的内参 */
Mat cameraMatrixL = (Mat_<double>(3, 3) << 521.9968289423960,    0.193781825760952,  3.170381390501823e+02,
    0,  5.214530041394086e+02,  2.270095751607359e+02,
    0, 0, 1);
Mat distCoeffL = (Mat_<double>(5, 1) << -0.046676800428881,   0.191455085015002,  6.032690937019287e-04, 6.166229616689191e-04,-0.208861729943118);

Mat cameraMatrixR = (Mat_<double>(3, 3) << 5.206114086236463e+02,   -0.612147235129832,  3.383974536382411e+02,
    0,  5.197935069524910e+02,  2.208827835671543e+02,
    0, 0, 1);
Mat distCoeffR = (Mat_<double>(5, 1) << -0.051260016266505,  0.211633402347834,  1.478314447315426e-04, 5.654138095156142e-04,-0.242455499532284);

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
    cam.set(CAP_PROP_BUFFERSIZE, 1);

    map_init();
    sgbm_init();

    //采用C模式对Txt进行写出
 
  //写模式打开txt

 
    
	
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
        float time_s =  end_time.tv_sec - start_time.tv_sec + 0.000001*( end_time.tv_usec - start_time.tv_usec);
        printf("use time: %f ms\n", time_s);
        return;
    }
    printf("errrrr  flag \n");
    return;
    
}


Mat img_raw;
Mat left_img , right_img;
bool thread_stop = false;
int capture_img()
{
    cout<<"main Thread capture_img is running..."<<endl;
    //Mat img_read_i;
    Mat_Time Mat_Time_i;
    timeval time_stamp_i,start_time;
    float time_run ;
    //extern VideoCapture cam;

    unsigned int save_times = 0;
    gettimeofday( &start_time, NULL );
    
    while (! thread_stop)
    {
        usleep(120 * 1000);                    //每秒记录5次
        gettimeofday( &time_stamp_i, NULL );
        //double time_run_ms =  1000*(time_stamp_i.tv_sec - start_time.tv_sec) + 0.001*( time_stamp_i.tv_usec - start_time.tv_usec);
        //if(time_run_ms < 200*save_times) continue; //5s一次处理
        save_times++;
        cam.read(Mat_Time_i.img); // 读帧
        if (Mat_Time_i.img.empty()) {
            printf("img_read_i.empty() \n");
            return 0;
        }
        //gettimeofday( &time_stamp_i, NULL );
        float time_s =  time_stamp_i.tv_sec  + 0.000001* time_stamp_i.tv_usec ;
        //printf("use time: %f s Mat_vector.size() = %d  Mat_vector.capacity() =%d \n", time_s,Mat_vector.size(),Mat_vector.capacity());
        Mat_Time_i.time_stamp = time_s;
        Mat_vector.push_back(Mat_Time_i);
        if (Mat_vector.size() > 15) Mat_vector.erase(   Mat_vector.begin(), Mat_vector.begin() + Mat_vector.size() -15);
    }
    
    return 1;

}
/* 停止捕捉线程 函数*/
void stop_cap_thread_func()
{
    thread_stop = true;
	cout<<" exit from main Thread"<<endl;
}

bool read_img(Mat *img_out,float target_time)
{
    bool is_get_img= false;
    usleep(500 * 1000);         //确保双目多读几张
    for (int i = 0; i <Mat_vector.size();i++)
    {
        if (Mat_vector[i].time_stamp < target_time ) continue;
        *img_out = Mat_vector[i].img;
        is_get_img = true;
        break;

    }

    //cout<<" target_time = "<< target_time <<endl;
    return is_get_img;
}






/* 计算全视差图*/
Mat left_disp,right_disp;
Mat filtered_disp;
int calcu_img_full()
{
    //read_img();         //左右视图读取 校正
    // 计算深度图
    record_time(0);
    left_matcher->compute(rectifyImageL, rectifyImageR, left_disp);
    right_matcher->compute(rectifyImageR, rectifyImageL, right_disp);

    //printf("finish to compute!\n");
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
    
    //read_img();         //左右视图读取 校正
    crop_img(x_min,y_min,x_max,y_max);
    // 计算深度图
    record_time(0);
    left_matcher->compute(crop_left, crop_right, left_disp);
    right_matcher->compute(crop_right, crop_left, right_disp);

    //printf("finish to compute!\n");
    record_time(1);

    wls_fil(left_disp,crop_left,right_disp);      //视差图滤波
    //cout << "type = " << filtered_disp.type() << endl;
    cv::Rect roi_rect = cv::Rect(Rect(x_min + 80, y_min,x_max - x_min-80,y_max- y_min));
    filtered_disp = Mat(filtered_disp,Rect(80,0,x_max - x_min-80,y_max -y_min));
    filtered_disp.copyTo(pop_crop_img(roi_rect));
    filtered_disp = pop_crop_img;

    return 1;
}



/*wls滤波*/

int wls_fil(Mat left_disp,Mat rectifyImageL, Mat right_disp)
{   
    //record_time(0);
    //RightMatcher 初始化
    float lmbda = 8000.;
    float sigma = 1.5;
    auto wls_filter = cv::ximgproc::createDisparityWLSFilter(left_matcher);
    wls_filter->setLambda(lmbda);
    wls_filter->setSigmaColor(sigma);

    //不确定参数位置对不对。  这里得到滤波后的深度图了
    wls_filter->filter(left_disp, rectifyImageL, filtered_disp,right_disp);

    //printf("finish to filter!\n");
    //record_time(1);
    return 1;
}

#define BallRadius  100      //信标半径 75mm
//x为横向坐标，y为纵向坐标  自动转换到球心的相机坐标
void get_threeD(int x,int y,float *cx,float *cy,float *cz)
{
    Mat threeD_img = Mat(480,640,CV_32FC3);
    filtered_disp.setTo(0, filtered_disp < 0); 
    reprojectImageTo3D(filtered_disp,threeD_img,Q);
    threeD_img = threeD_img *16;
    printf("in cam ,position of (u,v) is ( %f , %f , %f)\n",threeD_img.at<cv::Vec3f>(y, x)[0],threeD_img.at<cv::Vec3f>(y, x)[1],threeD_img.at<cv::Vec3f>(y, x)[2]);
    float cx_face,cy_face,cz_face,distance;
    cx_face = threeD_img.at<cv::Vec3f>(y, x)[0];
    cy_face = threeD_img.at<cv::Vec3f>(y, x)[1];
    cz_face = threeD_img.at<cv::Vec3f>(y, x)[2];
    distance = pow((pow(cx_face,2) + pow(cy_face,2) + pow(cz_face,2)),0.5);
    *cx = cx_face   + BallRadius * cx_face/distance;
    *cy = cy_face   + BallRadius * cy_face/distance;
    *cz = cz_face   + BallRadius * cz_face/distance;
}
void get_closed_point(int u_min,int u_max,int v_min,int v_max,float *cx,float *cy,float *cz)
{
    Mat threeD_img = Mat(480,640,CV_32FC3);
    filtered_disp.setTo(0, filtered_disp < 0); 
    reprojectImageTo3D(filtered_disp,threeD_img,Q);
    threeD_img = threeD_img *16;
    int x0 = (int)((u_min + u_max + 80)/2);
    int y0 = (int)((v_min + v_max)/2);
    int half_weight = (int)((u_max - u_min )/2);
    int half_hight = (int)((v_max - v_min )/2);
    int x_best = x0;
    int y_best = y0;
    float cx0,cy0,cz0;
    cz0 = threeD_img.at<cv::Vec3f>(y0, x0)[2];
    float cz_tmp,cz_min;
    cz_min = cz0;
    /*开始往左搜索*/
    for (int i=1;i<half_weight;i++)
    {
            cz_tmp  =   threeD_img.at<cv::Vec3f>(y0, x0-i)[2];
            if (cz_tmp >= cz_min)    {
                x_best = x0 -(i-1);
                break;}
            cz_min = cz_tmp;
    }
    if (x_best == x0)   /* 左边没有更近的，往右边找*/
    {
        for (int i=1;i<half_weight;i++)
        {
                cz_tmp  =   threeD_img.at<cv::Vec3f>(y0, x0+i)[2];
                if (cz_tmp >= cz_min)    {
                    x_best = x0 +(i-1);
                    break;}
                cz_min = cz_tmp;
        }
    }
    /*开始往上搜索*/
    for (int i=1;i<half_hight;i++)
    {
            cz_tmp  =   threeD_img.at<cv::Vec3f>(y0 -i, x_best)[2];
            if (cz_tmp >= cz_min)    {
                y_best = y0 -(i-1);
                break;}
            cz_min = cz_tmp;
    }
    if (y_best == y0)   /* 上边没有更近的，往下边找*/
    {
        for (int i=1;i<half_hight;i++)
        {
                cz_tmp  =   threeD_img.at<cv::Vec3f>(y0 + i, x_best)[2];
                if (cz_tmp >= cz_min)    {
                    y_best = y0 +(i-1);
                    break;}
                cz_min = cz_tmp;
        }
    }
    
    float cx_face,cy_face,cz_face,distance;
    cx_face = threeD_img.at<cv::Vec3f>(y_best, x_best)[0];
    cy_face = threeD_img.at<cv::Vec3f>(y_best, x_best)[1];
    cz_face = threeD_img.at<cv::Vec3f>(y_best, x_best)[2];
    distance = pow((pow(cx_face,2) + pow(cy_face,2) + pow(cz_face,2)),0.5);
    *cx = cx_face   + BallRadius * cx_face/distance;
    *cy = cy_face   + BallRadius * cy_face/distance;
    *cz = cz_face   + BallRadius * cz_face/distance;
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


float ball_x_w = 0.;    //初次记录信标在世界坐标系下的坐标
float ball_y_w = 0.;
float odom_bia_x = 0.;  //里程计漂移量
float odom_bia_y = 0.;

/*
    这一部分重写了，输入为未校正的5M镜头图像的坐标Xi,Yi，需要用undistortPoints()校正坐标Xir,Yir
    然后将Xir,Yir按粗略公式：
    Xl = -39 + 0.416 * Xi
    Yl = -61 + 0.443 * Yi
    转换到left图像坐标，从而裁剪
    输入图像size 1920*1440      有效范围 （300~1630）*（150~1220）
*/
int detect_start_sig(int num,int *x_min,int *y_min,int *x_max,int *y_max,float *cx,float *cy,float *cz,float target_time_stamp)
{
    if (num <= 0) return 0;
    int ret = 0;
    
    pop_crop_img = Mat::zeros(480,640,CV_16SC1);
    static int img_id =-1;
    vector<Point2f> point_list;
    vector<Point2f> out_list;
    Point2f point_min,point_max ;
    // 将对应帧的图像得到，并进行基本的处理
    ret = read_img(&img_raw,target_time_stamp);
    cout<<"开始处理图像..."<<endl;
    if (ret <= 0) {
            cout<<"没有可处理图像..."<<endl;
            return -1;}
    right_img = img_raw(Range(0,480), Range(0,640));
    left_img = img_raw(Range(0,480), Range(640,1280));
    flip(right_img, right_img, -1);
    flip(left_img , left_img , -1);
    cvtColor(left_img, grayImageL, COLOR_BGR2GRAY);
    cvtColor(right_img, grayImageR, COLOR_BGR2GRAY);
     /*
        经过remap之后，左右相机的图像已经共面并且行对准了
    */
    remap(grayImageL, rectifyImageL, mapLx, mapLy, INTER_LINEAR);
    remap(grayImageR, rectifyImageR, mapRx, mapRy, INTER_LINEAR);

    //for (int i = 0;i < num;i++)
    for (int i = 0;i < 1;i++)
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
        get_closed_point(u_min,u_max,v_min,v_max,cx,cy,cz);
        //get_threeD((int)((u_min + u_max + 80)/2),(int)((v_min + v_max)/2),cx,cy,cz);
        //将cx,cy,cz转到舵机坐标系
        //cam_to_sg(cx,cy,cz);
        float xi,yi,zi;
        cam_to_imu(cx,cy,cz,&xi,&yi,&zi);
        cout<<"the position in imu : xi = "<< xi <<" yi = " << yi << " zi = " << zi <<endl;
        if (abs(zi -BallHight) >= 30 )       //计算高度误差超过3cm
        {
            printf("failed position ,cannot be used for checking!!!!\n");
            return -1;
        }
        float xo,yo,zo,ox,oy,oz,ow,th_xy;     //获取里程计的位姿
        unsigned int imu_ms;
        get_IMU_by_time(target_time_stamp,&imu_ms,&xo,&yo,&zo,&ow,&ox,&oy,&oz);
        float quat[4] ={ow,ox,oy,oz};
        quat2euler(quat,&th_xy);
        float detX,detY;
        imu_to_world(xi,yi,zi,th_xy,&detX,&detY);
        //初次见到信标，将位置记录下来
        if ((float)0. == ball_x_w)
        {
            ball_x_w = detX + xo;
            ball_y_w = detY + yo;
        }
        else
        {
            check_odom(xo,yo,detX,detY);
            bias_write(imu_ms,target_time_stamp );

        }
        cx++;
        cy++;
        cz++;
        save_img(img_id);
    }
    
    
    

    return 1;

}

void RxV(float R[3][3],float Vin[3],float Vout[3])
{
    Vout[0] = R[0][0]*Vin[0] + R[0][1]*Vin[1] + R[0][2]*Vin[2] ;
    Vout[1] = R[1][0]*Vin[0] + R[1][1]*Vin[1] + R[1][2]*Vin[2] ;
    Vout[2] = R[2][0]*Vin[0] + R[2][1]*Vin[1] + R[2][2]*Vin[2] ;

}

void cam_to_sg(float *cx,float *cy,float *cz)
{
    float Vin[3]={cx[0],cy[0],cz[0]};
    float Vout[3];
    float R[3][3];
    cv::Mat xRotate = (cv::Mat_<float>(3, 1) << -80.60000094732163*CV_PI/180. , 0.5760800016458703*CV_PI/180., -0.16741943819898986*CV_PI/180.);
    cv::Mat rotateX;
    cv::Rodrigues(xRotate, rotateX);
    for (int i =0;i<=2;i++)
    {
        for (int j = 0;j<=2;j++)
            R[i][j] = rotateX.at<float>(i,j);
    }
    float T[3] = {103.02327799 + 10.0 +50.0, -1.81764265 -10.0, -26.05178001 +4.0};			//到舵机的裁剪的补偿
    RxV(R,Vin,Vout);
    Vout[0] = Vout[0] + T[0];
	Vout[1] = Vout[1] + T[1];
	Vout[2] = Vout[2] + T[2];
    sg_x = (signed int)Vout[0];
    sg_y = (signed int)Vout[1];
    sg_z = (signed int)Vout[2];
    cout << "sg_x = "<<sg_x<< "sg_y = "<<sg_y<< "sg_z = "<<sg_z<<endl;
}

/*
    将信标的相机坐标 转为imu坐标
    R、T根据PNP解算出来
*/
void cam_to_imu(float *cx,float *cy,float *cz,float *xi,float *yi,float *zi)
{
    float Vin[3]={cx[0],cy[0],cz[0]};
    float Vout[3];
    float R[3][3];
    
    cv::Mat xRotate = (cv::Mat_<float>(3, 1) << -(81.85364661610454 )*CV_PI/180. , -0.878932155552169*CV_PI/180., -0.638217639512812*CV_PI/180.);  //将倾斜角补偿到 信标中心的高度始终不变
    cv::Mat rotateX;
    cv::Rodrigues(xRotate, rotateX);
    for (int i =0;i<=2;i++)
    {
        for (int j = 0;j<=2;j++)
            R[i][j] = rotateX.at<float>(i,j);
    }
    float T[3] = {7.22517058 + 10.0, 153.85329092 -10.0, 99.78340667 +5.0 };			//IMU裁剪的补偿     z轴补偿
    RxV(R,Vin,Vout);
    *xi = Vout[0] + T[0];
	*yi = Vout[1] + T[1];
	*zi = Vout[2] + T[2];
    //*xi = (signed int)Vout[0];
    //*yi = (signed int)Vout[1];
    //*zi = (signed int)Vout[2];
    //cout << "imu_x = "<<*xi<< "imu_y = "<<*yi<< "imu_z = "<<*zi<<endl;
}

//atan2函数
float atan2_func(float y, float x)
{
	float th = atan(y/x);
	if (x>=0) return th;
	else if (th > 0) return (th -PI);
	else if (th < 0) return (th +PI);
	else return th;
}

//四元数转欧拉角  只取xy平面转角度数就可  4个数实时刷新，怕取数时取错
void quat2euler(float quat[4] ,float *th_xy) {
    float R[3][3];
    R[0][0] = 1 - 2 * (quat[2] * quat[2] + quat[3] * quat[3]);
    //R[0][1] = 2 * (quat[1] * quat[2] - quat[0] * quat[3]);
    //R[0][2] = 2 * (quat[0] * quat[2] + quat[1] * quat[3]);
    R[1][0] = 2 * (quat[1] * quat[2] + quat[0] * quat[3]);
    //R[1][1] = 1 - 2 * (quat[1] * quat[1] + quat[3] * quat[3]);
    //R[1][2] = 2 * (quat[2] * quat[3] - quat[0] * quat[1]);
    //R[2][0] = 2 * (quat[1] * quat[3] - quat[0] * quat[2]);
    //R[2][1] = 2 * (quat[0] * quat[1] + quat[2] * quat[3]);
    //R[2][2] = 1 - 2 * (quat[1] * quat[1] + quat[2] * quat[2]);
    /*
    *phi = atan2(R[2][1], R[2][2]);
    *theta = asin(-R[2][0]);
    *psi = atan2(R[1][0], R[0][0]);
    */
    *th_xy = atan2_func(R[1][0], R[0][0]);
}

/*
    将信标的imu坐标转为世界坐标增量 ΔX ΔY （ΔZ）
    旋转矩阵 Rw /xy平面的转角 根据对应时间戳的四元数得来
*/
void imu_to_world(float xi,float yi,float zi,float th_xy,float *detX,float *detY)
{
    float Vin[3]={xi,yi,zi};
    float Vout[3];
    float R[3][3];
    *detX = xi * cos(th_xy + IMU_Th_err) -yi * sin(th_xy + IMU_Th_err);
    *detY = xi * sin(th_xy + IMU_Th_err) +yi * cos(th_xy + IMU_Th_err);
    
    
    
    cout << "  detX = "<<*detX<< "  detY = "<<*detY<<endl;
}

/*
    在认为姿态绝对正确的前提下，detX和detY也是高精度，那么信标坐标的差错就由里程计的xo与yo造成

*/
void check_odom(float xo,float yo,float detX,float detY)
{
    odom_bia_x =  ball_x_w -(xo + detX);
    odom_bia_y =  ball_y_w -(yo + detY);

}

//  写文件 将 imu位姿信息写入文件中
FILE *fid1;
void open_bias_txt()
{
    fid1 = fopen("Odom_bias.txt","w");        //a+
        
    if(fid1 == NULL)
        {
            printf("打开bias失败!!!!!\n");
            return;
        }
}
void close_bias_txt()
{
    fclose(fid1);
}
void bias_write(unsigned int imu_ms,float time_stamp )
{
    fprintf(fid1,"%u\t\t%f\t\t%f\t\t%f\t\t\n",imu_ms,time_stamp,odom_bia_x,odom_bia_y); 
    printf("odom_bia_x=  %f  odom_bia_y =%f \n",odom_bia_x,odom_bia_y);
}