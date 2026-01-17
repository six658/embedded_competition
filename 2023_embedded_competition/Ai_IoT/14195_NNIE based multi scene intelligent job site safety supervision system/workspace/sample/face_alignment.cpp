/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */


#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include "face_alignment.h"
//#include <stdio.h>
using namespace cv;
using namespace std;

//typedef struct _tag__stFaceRect{
//    int top;
//    int bottom;
//    int left;
//    int right;
//    float points_x[5];
//    float points_y[5];
//} stFaceRect;

class FaceAlignment{
private:
    cv::Mat stdLandmark=cv::Mat::zeros(cv::Size(2,5),CV_32FC1);
public:
    FaceAlignment();
    ~FaceAlignment();
    int getKeypoint(stFaceRect& results, float* Keypoints);
    int SimTransform(const cv::Mat oriImg, const float* Keys, cv::Mat& correctImg);
};

namespace FacePreprocess {
    cv::Mat meanAxis0(const cv::Mat &src);
    cv::Mat elementwiseMinus(const cv::Mat &A, const cv::Mat &B);
    cv::Mat varAxis0(const cv::Mat &src);
    int MatrixRank(cv::Mat M);
    cv::Mat similarTransform(cv::Mat src, cv::Mat dst);
}

FaceAlignment::FaceAlignment()
{
    float stdkeys[] = {38.2946, 51.6963,
                       73.5318, 51.5014,
                       56.0252, 71.7366,
                       41.5493, 92.3655,
                       70.7299, 92.2041};
    for(int i = 0; i < 5; i++){
        stdLandmark.at<float>(i, 0) = stdkeys[2 * i];
        stdLandmark.at<float>(i, 1) = stdkeys[2 * i + 1];
    }
}

FaceAlignment::~FaceAlignment()
{
}

int FaceAlignment::getKeypoint(stFaceRect& results, float* Keypoints)
{
    for(int i = 0; i < 5; i++)
    {
        Keypoints[i] = results.points_x[i];
    }
    for(int j = 0; j < 5; j++)
    {
        Keypoints[j + 5] = results.points_y[j];
    }
    return 0;
}

int FaceAlignment::SimTransform(const cv::Mat oriImg, const float* Keys, cv::Mat& correctImg)
{
    if(oriImg.data == NULL || oriImg.cols <= 0 || oriImg.rows <= 0){
        printf("Error Image Data\n");
        return -1;
    }
    if (oriImg.channels() != 3){
        printf("InputData channels is 3\n");
        return -2;
    }
    cv::Mat landmark=cv::Mat::zeros(cv::Size(2,5),CV_32FC1);
    for(int i = 0; i < 5; i++){
        landmark.at<float>(i, 0) = Keys[i];
        landmark.at<float>(i, 1) = Keys[i + 5];
    }
    cv::Mat T=FacePreprocess::similarTransform(landmark,stdLandmark);
    printf("T:\n");
    for(int i = 0; i < T.rows; i++){
        for(int j = 0; j < T.cols; j++){
            printf("%.4f ", T.at<float>(i, j));
        }
        printf("\n");
    }
    cv::Mat transT=T.rowRange(0,2).clone();
    cv::warpAffine(oriImg,correctImg,transT,cv::Size(112,112));
    return 0;
}

//namespace FacePreprocess
cv::Mat FacePreprocess::meanAxis0(const cv::Mat &src)
{
    int num = src.rows;
    int dim = src.cols;
    // x1 y1
    // x2 y2
    cv::Mat output(1, dim, CV_32F);
    for(int i = 0 ; i <  dim; i++)
    {
        float sum = 0 ;
        for(int j = 0 ; j < num ; j++)
        {
            sum+=src.at<float>(j,i);
        }
        output.at<float>(0,i) = sum/num;
    }

    return output;
}

cv::Mat FacePreprocess::elementwiseMinus(const cv::Mat &A,const cv::Mat &B)
{
    cv::Mat output(A.rows,A.cols,A.type());

    assert(B.cols == A.cols);
    if(B.cols == A.cols)
    {
        for(int i = 0 ; i <  A.rows; i ++)
        {
            for(int j = 0 ; j < B.cols; j++)
            {
                output.at<float>(i,j) = A.at<float>(i,j) - B.at<float>(0,j);
            }
        }
    }
    return output;
}

cv::Mat FacePreprocess::varAxis0(const cv::Mat &src)
{
    cv::Mat temp_ = elementwiseMinus(src,meanAxis0(src));
    cv::multiply(temp_ ,temp_ ,temp_ );
    return meanAxis0(temp_);

}

int FacePreprocess::MatrixRank(cv::Mat M)
{
    cv::Mat w, u, vt;
    cv::SVD::compute(M, w, u, vt);
    cv::Mat1b nonZeroSingularValues = w > 0.0001;
    int rank = cv::countNonZero(nonZeroSingularValues);
    return rank;

}

//普适分析
cv::Mat FacePreprocess::similarTransform(cv::Mat src,cv::Mat dst)
{
    int num = src.rows;
    int dim = src.cols;
    cv::Mat src_mean = meanAxis0(src);
    cv::Mat dst_mean = meanAxis0(dst);
    cv::Mat src_demean = elementwiseMinus(src, src_mean);
    cv::Mat dst_demean = elementwiseMinus(dst, dst_mean);
    cv::Mat A = (dst_demean.t() * src_demean) / static_cast<float>(num);
    cv::Mat d(dim, 1, CV_32F);
    d.setTo(1.0f);
    if (cv::determinant(A) < 0) {
        d.at<float>(dim - 1, 0) = -1;

    }
    cv::Mat T = cv::Mat::eye(dim + 1, dim + 1, CV_32F);
    cv::Mat U, S, V;
    cv::SVD::compute(A, S,U, V);
    int rank = MatrixRank(A);
    if (rank == 0) {
        assert(rank == 0);

    } else if (rank == dim - 1) {
        if (cv::determinant(U) * cv::determinant(V) > 0) {
            T.rowRange(0, dim).colRange(0, dim) = U * V;
        } else {
            int s = d.at<float>(dim - 1, 0) = -1;
            d.at<float>(dim - 1, 0) = -1;

            T.rowRange(0, dim).colRange(0, dim) = U * V;
            cv::Mat diag_ = cv::Mat::diag(d);
            cv::Mat twp = diag_*V; //np.dot(np.diag(d), V.T)
            cv::Mat B = cv::Mat::zeros(3, 3, CV_8UC1);
            cv::Mat C = B.diag(0);
            T.rowRange(0, dim).colRange(0, dim) = U* twp;
            d.at<float>(dim - 1, 0) = s;
        }
    }
    else{
        cv::Mat diag_ = cv::Mat::diag(d);
        cv::Mat twp = diag_*V.t(); //np.dot(np.diag(d), V.T)
        cv::Mat res = U* twp; // U
        T.rowRange(0, dim).colRange(0, dim) = -U.t()* twp;
    }
    cv::Mat var_ = varAxis0(src_demean);
    float val = cv::sum(var_).val[0];
    cv::Mat res;
    cv::multiply(d,S,res);
    float scale =  1.0/val*cv::sum(res).val[0];
    T.rowRange(0, dim).colRange(0, dim) = - T.rowRange(0, dim).colRange(0, dim).t();
    cv::Mat  temp1 = T.rowRange(0, dim).colRange(0, dim); // T[:dim, :dim]
    cv::Mat  temp2 = src_mean.t(); //src_mean.T
    cv::Mat  temp3 = temp1*temp2; // np.dot(T[:dim, :dim], src_mean.T)
    cv::Mat temp4 = scale*temp3;
    T.rowRange(0, dim).colRange(dim, dim+1)=  -(temp4 - dst_mean.t()) ;
    T.rowRange(0, dim).colRange(0, dim) *= scale;
    return T;
}
