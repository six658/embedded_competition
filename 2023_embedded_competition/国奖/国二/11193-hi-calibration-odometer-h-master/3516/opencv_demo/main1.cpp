#include<opencv2/opencv.hpp>
#include<iostream>
//#include <highgui.hpp>

using namespace cv;
using namespace std;


int main(int argc, char **argv)
{
    printf("opencv_demo_printf  test\n");
    //std::cout << "opencv_demo_cout  test" << std::endl;
    VideoCapture cam(0); 
    if (!cam.isOpened()){
        // cout << "cam open failed!" << endl;
        printf("cam open failed!\n");
        getchar();
        return -1;
    }
 
    //cout << "cam open success!" << endl;
    printf("cam open success!\n");
    cam.set(CAP_PROP_FRAME_WIDTH,1280);
    cam.set(CAP_PROP_FRAME_HEIGHT,480);
    cam.set(CAP_PROP_FOURCC ,cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));

    //namedWindow("cam_raw");
    //namedWindow("left");
    //namedWindow("right");
    Mat img_raw;
    Mat left_img,right_img;
 
    for(;;){
        cam.read(img_raw); // 读帧
        if (img_raw.empty()) break; 
        left_img = img_raw(cv::Range(0,480), Range(0,640));
        right_img = img_raw(cv::Range(0,480), Range(640,1280));
        //imshow("cam_raw", img_raw); // 显示每一帧
        //imshow("left", left_img); 
        //imshow("right", right_img); 
        imwrite("left_img.jpg",left_img);
        imwrite("right_img.jpg",right_img);
 
        //if (waitKey(5) == 'q') break; // 键入q停止
    }
    printf("img_raw.empty()\n");
 
    return 0;


}
