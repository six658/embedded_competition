#include <iostream>
#include <fstream>
#include <sstream>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/dnn.hpp>
#include "Human_detect.h"
//修改
#include "hi_mipi_tx.h"
#include "sample_comm_nnie.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "misc_util.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
//OPENCV


using namespace std;
using namespace cv;
//修改：添加DNN模块+yolo部分
using namespace dnn;
class FastestDet
{
public:
	FastestDet(float confThreshold, float nmsThreshold);
	void detect(Mat& frame,VIDEO_FRAME_INFO_S *dstFrm);
private:
	const int inpWidth = 512;
	const int inpHeight = 512;
	vector<string> class_names={
    "person",
    "bicycle",
    "car",
    "motorcycle",
    "airplane",
    "bus",
    "train",
    "truck",
    "boat",
    "traffic light",
    "fire hydrant",
    "stop sign",
    "parking meter",
    "bench",
    "bird",
    "cat",
    "dog",
    "horse",
    "sheep",
    "cow",
    "elephant",
    "bear",
    "zebra",
    "giraffe",
    "backpack",
    "umbrella",
    "handbag",
    "tie",
    "suitcase",
    "frisbee",
    "skis",
    "snowboard",
    "sports ball",
    "kite",
    "baseball bat",
    "baseball glove",
    "skateboard",
    "surfboard",
    "Human racket",
    "bottle",
    "wine glass",
    "cup",
    "fork",
    "knife",
    "spoon",
    "bowl",
    "banana",
    "apple",
    "sandwich",
    "orange",
    "broccoli",
    "carrot",
    "hot dog",
    "pizza",
    "donut",
    "cake",
    "chair",
    "couch",
    "potted plant",
    "bed",
    "dining table",
    "toilet",
    "tv",
    "laptop",
    "mouse",
    "remote",
    "keyboard",
    "cell phone",
    "microwave",
    "oven",
    "toaster",
    "sink",
    "refrigerator",
    "book",
    "clock",
    "vase",
    "scissors",
    "teddy bear",
    "hair drier",
    "toothbrush"
    };
	int num_class;

	float confThreshold;
	float nmsThreshold;
	Net net;
	void drawPred(float conf, int left, int top, int right, int bottom, Mat& frame, int classid);
};

FastestDet::FastestDet(float confThreshold, float nmsThreshold)
{
	this->confThreshold = confThreshold;
	this->nmsThreshold = nmsThreshold;

	this->net = readNet("/userdata/models/FastestDet.onnx");
	this->num_class = class_names.size();
}

void FastestDet::drawPred(float conf, int left, int top, int right, int bottom, Mat& frame, int classid)   // Draw the predicted bounding box
{
	//Draw a rectangle displaying the bounding box
	rectangle(frame, Point(left, top), Point(right, bottom), Scalar(0, 0, 255), 2);

	//Get the label for the class name and its confidence
	string label = format("%.2f", conf);
	label = this->class_names[classid] + ":" + label;

	//Display the label at the top of the bounding box
	int baseLine;
	Size labelSize = getTextSize(label, FONT_HERSHEY_SIMPLEX, 0.5, 1, &baseLine);
	top = max(top, labelSize.height);
	//rectangle(frame, Point(left, top - int(1.5 * labelSize.height)), Point(left + int(1.5 * labelSize.width), top + baseLine), Scalar(0, 255, 0), FILLED);
	putText(frame, label, Point(left, top), FONT_HERSHEY_SIMPLEX, 0.75, Scalar(0, 255, 0), 1);
}

inline float sigmoid(float x)
{
	return 1.0 / (1 + expf(-x));
}

void FastestDet::detect(Mat& frame,VIDEO_FRAME_INFO_S *dstFrm)
{
	Mat blob = blobFromImage(frame, 1 / 255.0, Size(this->inpWidth, this->inpHeight), Scalar(0, 0, 0), false, false);
	this->net.setInput(blob);
	vector<Mat> outs;
	this->net.forward(outs, this->net.getUnconnectedOutLayersNames());

	int num_proposal = outs[0].size[0];
	int nout = outs[0].size[1];
	/////generate proposals
	vector<float> confidences;
	vector<Rect> boxes;
	vector<int> classIds;
	
	int i = 0, j = 0, row_ind = 0; ///box_score, xmin,ymin,xamx,ymax,class_score
	const int num_grid_x = 32;
	const int num_grid_y = 32;
	float* pdata = (float*)outs[0].data;
	
	for (i = 0; i < num_grid_y; i++)
	{
		for (j = 0; j < num_grid_x; j++)
		{
			Mat scores = outs[0].row(row_ind).colRange(5, nout);
			Point classIdPoint;
			double max_class_socre;
			// Get the value and location of the maximum score
			minMaxLoc(scores, 0, &max_class_socre, 0, &classIdPoint);
			max_class_socre *= pdata[0];
			if (max_class_socre > this->confThreshold)
			{
				const int class_idx = classIdPoint.x;
				float cx = (tanh(pdata[1]) + j) / (float)num_grid_x;  ///cx
				float cy = (tanh(pdata[2]) + i) / (float)num_grid_y;   ///cy
				float w = sigmoid(pdata[3]);   ///w
				float h = sigmoid(pdata[4]);  ///h
				
				cx *= float(frame.cols);
				cy *= float(frame.rows);
				w *= float(frame.cols);
				h *= float(frame.rows);

				int left = int(cx - 0.5 * w);
				int top = int(cy - 0.5 * h);

				confidences.push_back((float)max_class_socre);
				boxes.push_back(Rect(left, top, int(w), int(h)));
				classIds.push_back(class_idx);
			}
			row_ind++;
			pdata += nout;
		}
	}

	// Perform non maximum suppression to eliminate redundant overlapping boxes with
	// lower confidences
	vector<int> indices;
	dnn::NMSBoxes(boxes, confidences, this->confThreshold, this->nmsThreshold, indices);
    if(indices.size()>0)
    {
        printf("有检测到东西\n");
    }
	for (size_t i = 0; i < indices.size(); ++i)
	{
		int idx = indices[i];
		// Rect box = boxes[idx];
        // //修改，改画图为画视频帧
        // RectBox boxs[32] = { 0 }; // 32: Human_OBJ_MAX
        // boxs[i].xmin = box.x;
        // boxs[i].ymin = box.y;
        // boxs[i].xmax = box.x + box.width;
        // boxs[i].ymax = box.y + box.height;
        // MppFrmDrawRects(dstFrm, boxs, i, RGB888_RED, 2);
        std::string label = " ";
	    label = this->class_names[classIds[idx]] + ":" + label+"\n";
        printf("%s", label.c_str());

	}
}



// 假设你已经获取到了 message 字符串

// 分割字符串函数
void splitString(const char* str, int chunkSize, char** chunks) {
    int length = strlen(str);
    int numChunks = (length + chunkSize - 1) / chunkSize; // 计算需要分割的段数

    for (int i = 0; i < numChunks; i++) {
        strncpy(chunks[i], str + i * chunkSize, chunkSize);
    }
}


//串口通信函数定义

int uartFd = 0;
//图片传输2.0

// 将JPEG文件转换为字符串
   char* jpegToBase64( const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (file == NULL) {
        printf("无法打开文件\n");
        return NULL;
    }

    // 计算文件大小
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, 0, SEEK_SET);

    // 分配内存存储文件数据
    char* buffer = (char*)malloc(size);
    if (buffer == NULL) {
        printf("内存分配失败\n");
        fclose(file);
        return NULL;
    }

    // 读取文件数据
    size_t read_size = fread(buffer, 1, size, file);
    if (read_size != size) {
        printf("读取文件失败\n");
        fclose(file);
        free(buffer);
        return NULL;
    }

    fclose(file);

    // 计算Base64字符串长度
    size_t b64_length = ((size + 2) / 3) * 4;
    if (size % 3 != 0) {
        b64_length += 4;
    }

    // 分配内存存储Base64字符串
    char* b64_string = (char*)malloc(b64_length + 1);
    if (b64_string == NULL) {
        printf("内存分配失败\n");
        free(buffer);
        return NULL;
    }

    // 编码文件数据为Base64字符串
    const char* charset = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t i, j;
    for (i = 0, j = 0; i < size; i += 3, j += 4) {
        uint32_t octet1 = i < size ? (unsigned char)buffer[i] : 0;
        uint32_t octet2 = i + 1 < size ? (unsigned char)buffer[i + 1] : 0;
        uint32_t octet3 = i + 2 < size ? (unsigned char)buffer[i + 2] : 0;

        uint32_t trit1 = (octet1 & 0xFC) >> 2;
        uint32_t trit2 = ((octet1 & 0x03) << 4) | ((octet2 & 0xF0) >> 4);
        uint32_t trit3 = ((octet2 & 0x0F) << 2) | ((octet3 & 0xC0) >> 6);
        uint32_t trit4 = octet3 & 0x3F;

        b64_string[j] = charset[trit1];
        b64_string[j + 1] = charset[trit2];
        b64_string[j + 2] = i + 1 < size ? charset[trit3] : '=';
        b64_string[j + 3] = i + 2 < size ? charset[trit4] : '=';
    }

    b64_string[b64_length] = '\0';

    free(buffer);
    return b64_string;
}

void sendingmessage(char *messagesend)
{
    char* AT = NULL;  //检测AT是否正常
    char* CPIN = NULL;//检查SIM卡状态
    char* CSQ = NULL;//查询当前信号
    char* CGREG = NULL;//查询数据是否可用
    char* CGDCONT = NULL;//设置APN
    char* MIPCALL1 = NULL;//查询IP
    char* HTTPSET = NULL;//设置HTTPURL参数，设置查询网站地址
    char* HTTPDATA = NULL;//POST字符长度
   
    char* HTTPACT1 = NULL;//开始POST业务
    char* MIPCALL0 = NULL;//释放IP
    char* HTTPREADlength = NULL;//从模块中读取指定的长度
    char* HTTPACT0 = NULL;//开始GET业务
    char* HTTPREAD = NULL;//从模块中读取收到的服务器

    char str[] = "\r\n";
    strcat(messagesend,str);//在每个messagesend后面添加一个\r\n
    
    int lengthstart =strlen(messagesend);//获取发送的第i段图片字符串长度
    
    char passstring[256] ; // 请确保在此之前已经使用 malloc 分配了足够的内存空间//定义发送的命令以及命令字符串的长度  类似于"AT+HTTPDATA=400\r\n";
    sprintf(passstring, "AT+HTTPDATA=%d\r\n", lengthstart);//拼接字符串与数字（图片字符串长度）

    AT = "ATI\r\n"; /* AT命令检测 */
    CPIN = "AT+CPIN?\r\n"; /* 查询SIM卡 */
    CSQ = "AT+CSQ?\r\n";//查询当前信号
    CGREG = "AT+CGREG?\r\n";//查询数据是否可用
    CGDCONT = "AT+CGDCONT=1,\"IP\",\"cmnet\"\r\n";//设置APN
    MIPCALL1 = "AT+MIPCALL=1\r\n";//命令6查询IP
    HTTPSET = "AT+HTTPSET=\"URL\",\"http://121.36.195.184:9596/save_image\"\r\n"; //命令7设置HTTPURL参数，设置查询网站地址
    HTTPDATA = passstring;//命令8POST字符长度，详细见上面定义
    HTTPACT1 = "AT+HTTPACT=1,30\r\n";//开始POST业务
    MIPCALL0 = "AT+MIPCALL=0\r\n";//释放IP
    HTTPREADlength = "AT+HTTPREAD=0,196\r\n";//从模块中读取指定的长度
    HTTPACT0 = "AT+HTTPACT=0\r\n";//开始GET业务
    HTTPREAD = "AT+HTTPREAD=0,50\r\n";//从模块中读取收到的服务器


    unsigned char uartReadBuff1[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff2[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff3[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff4[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff5[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff6[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff7[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff8[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff9[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff10[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff11[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff12[2048] = { 0 }; /* 读取buff22222大小为2048 */
    unsigned char uartReadBuff13[2048] = { 0 }; /* 读取buff11111大小为2048 */
    unsigned char uartReadBuff14[2048] = { 0 }; /* 读取buff22222大小为2048 */



//################接收判断

    unsigned int RecvLen1 = 100;
    unsigned int ret1 = 0;

    unsigned int RecvLen2 = 100;
    unsigned int ret2 = 0;

    unsigned int RecvLen3 = 100;
    unsigned int ret3 = 0;

    unsigned int RecvLen4 = 100;
    unsigned int ret4 = 0;

    unsigned int RecvLen5 = 100;
    unsigned int ret5 = 0;

    unsigned int RecvLen6 = 100;
    unsigned int ret6 = 0;

    unsigned int RecvLen7 = 10000;
    unsigned int ret7 = 0;

    unsigned int RecvLen8 = 10000;
    unsigned int ret8 = 0;

    unsigned int RecvLen9 = 10000;
    unsigned int ret9 = 0;

    unsigned int RecvLen10 = 100;
    unsigned int ret10 = 0;

    unsigned int RecvLen11 = 100;
    unsigned int ret11 = 0;

    unsigned int RecvLen12 = 100;
    unsigned int ret12 = 0;

    unsigned int RecvLen13 = 100;
    unsigned int ret13 = 0;

    unsigned int RecvLen14 = 100;
    unsigned int ret14 = 0;


    int readLen1 = 0;
    int readLen2 = 0;
    int readLen3 = 0;
    int readLen4 = 0;
    int readLen5 = 0;
    int readLen6 = 0;
    int readLen7 = 0;
    int readLen8 = 0;
    int readLen9 = 0;
    int readLen10 = 0;
    int readLen11 = 0;
    int readLen12 = 0;
    int readLen13 = 0;
    int readLen14 = 0;
    /*
     * 串口初始化定义
     * Serial port initialization definition
     */
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        printf("uart1 open failed\r\n");
    }
    else {
        printf("uart33333 open successed\r\n");
        printf("passstring   %s\n", passstring);
       // printf("jpeg_string    %s\n", jpeg_string1);
       // printf("message   %s\n",message );
     //   printf("jpeg_string1    %s\n", jpeg_string1);
    }

        ret1 = UartSend(uartFd, (unsigned char*)AT, strlen(AT));
        readLen1 = UartRead(uartFd, uartReadBuff1, RecvLen1, 10); /* 1000 :time out */

        ret2 = UartSend(uartFd, (unsigned char*)CPIN, strlen(CPIN));
        readLen2 = UartRead(uartFd, uartReadBuff2, RecvLen2, 10); /* 1000 :time out */

        ret3 = UartSend(uartFd, (unsigned char*)CSQ, strlen(CSQ));
        readLen3 = UartRead(uartFd, uartReadBuff3, RecvLen3, 10); /* 1000 :time out */

        ret4 = UartSend(uartFd, (unsigned char*)CGREG, strlen(CGREG));
        readLen4 = UartRead(uartFd, uartReadBuff4, RecvLen4, 10); /* 1000 :time out */

        ret5 = UartSend(uartFd, (unsigned char*)CGDCONT, strlen(CGDCONT));
        readLen5 = UartRead(uartFd, uartReadBuff5, RecvLen5, 10); /* 1000 :time out */

        ret6 = UartSend(uartFd, (unsigned char*)MIPCALL1, strlen(MIPCALL1));
        readLen6 = UartRead(uartFd, uartReadBuff6, RecvLen6, 10); /* 1000 :time out */

        ret7 = UartSend(uartFd, (unsigned char*)HTTPSET, strlen(HTTPSET));
        readLen7 = UartRead(uartFd, uartReadBuff7, RecvLen7, 10); /* 1000 :time out */

        ret8 = UartSend(uartFd, (unsigned char*)HTTPDATA,strlen(HTTPDATA));
        readLen8 = UartRead(uartFd, uartReadBuff8, RecvLen8, 10); /* 1000 :time out */

        ret9 = UartSend(uartFd, (unsigned char*)messagesend, strlen(messagesend));
        readLen9 = UartRead(uartFd, uartReadBuff9, RecvLen9, 100); /* 1000 :time out */

       //发送第i段字符串的信息
        ret10 = UartSend(uartFd, (unsigned char*)HTTPACT1, strlen(HTTPACT1));
        readLen10 = UartRead(uartFd, uartReadBuff10, RecvLen10, 300); /* 1000 :time out */

        ret11 = UartSend(uartFd, (unsigned char*)MIPCALL0, strlen(MIPCALL0));
        readLen11 = UartRead(uartFd, uartReadBuff11, RecvLen11, 10); /* 1000 :time out */

        ret12 = UartSend(uartFd, (unsigned char*)HTTPREADlength, strlen(HTTPREADlength));
        readLen12 = UartRead(uartFd, uartReadBuff12, RecvLen12, 10); /* 1000 :time out */

        ret13 = UartSend(uartFd, (unsigned char*)HTTPACT0, strlen(HTTPACT0));
        readLen13 = UartRead(uartFd, uartReadBuff13, RecvLen13, 10); /* 1000 :time out */

        ret14 = UartSend(uartFd, (unsigned char*)HTTPREAD, strlen(HTTPREAD));
        readLen14 = UartRead(uartFd, uartReadBuff14, RecvLen14, 10); /* 1000 :time out */


        //发送是否成功#############################################################
        if (ret1 > 0) {
            printf("ATI111111   successed\r\n");

        }
        if (ret2 > 0) {
            printf("CPIN22222 successed\r\n");
        }
        if (ret3 > 0) {
            printf("3 successed\r\n");
        }
        if (ret4 > 0) {
            printf("4 successed\r\n");
        }
        if (ret5 > 0) {
            printf("5 successed\r\n");
        }
        if (ret6 > 0) {
            printf("6 successed\r\n");
        }
        if (ret7 > 0) {
            printf("7 successed\r\n");
        }
        if (ret8 > 0) {
            printf("8 successed\r\n");
        }

        if (ret9> 0) {
            printf("9 successed\r\n");
        }
         
       
        if (ret10 > 0) {
            printf("10 successed\r\n");
        }
        if (ret11 > 0) {
            printf("11 successed\r\n");
        }
        if (ret12 > 0) {
            printf("12 successed\r\n");
        }
        if (ret13 > 0) {
            printf("13 successed\r\n");
        }
        if (ret14 > 0) {
            printf("14 successed\r\n");
        }

        //￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥￥

        //数据读取%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
        if (readLen1 == -1) {
            printf("Uart read data1:%s\r\n", uartReadBuff1);
        }

        if (readLen2 == -1) {
            printf("Uart read data2:%s\r\n", uartReadBuff2);
        }
        if (readLen3 == -1) {
            printf("Uart read data3:%s\r\n", uartReadBuff3);
        }
        if (readLen4 == -1) {
            printf("Uart read data4:%s\r\n", uartReadBuff4);
        }

        if (readLen5 == -1) {
            printf("Uart read data5:%s\r\n", uartReadBuff5);
        }

        if (readLen6 == -1) {
            printf("Uart read data6:%s\r\n", uartReadBuff6);
        }
        if (readLen7 == -1) {
            printf("Uart read data7:%s\r\n", uartReadBuff7);
        }
        if (readLen8 == -1) {
            printf("Uart read data8:%s\r\n", uartReadBuff8);
        }
        if (readLen9 == -1) {
            printf("Uart read data9:%s\r\n", uartReadBuff9);
        }

        if (readLen10 == -1) {
            printf("Uart read data10:%s\r\n", uartReadBuff10);
        }
        if (readLen11 == -1) {
            printf("Uart read data11:%s\r\n", uartReadBuff11);
        }
        if (1) {
            printf("Uart read data12:%s\r\n", uartReadBuff12);
        }
        if (1) {
            printf("Uart read data13:%s\r\n", uartReadBuff13);
        }

        if (readLen14 == -1) {
            printf("Uart read data14:%s\r\n", uartReadBuff14);
        }

// free(passstring);

}


static IVE_SRC_IMAGE_S pstSrc;
static IVE_DST_IMAGE_S pstDst;
static IVE_CSC_CTRL_S stCscCtrl;

static HI_VOID IveImageParamCfg(IVE_SRC_IMAGE_S *pstSrc, IVE_DST_IMAGE_S *pstDst,
    VIDEO_FRAME_INFO_S *srcFrame)
{
    pstSrc->enType = IVE_IMAGE_TYPE_YUV420SP;
    pstSrc->au64VirAddr[0] = srcFrame->stVFrame.u64VirAddr[0];
    pstSrc->au64VirAddr[1] = srcFrame->stVFrame.u64VirAddr[1];
    pstSrc->au64VirAddr[2] = srcFrame->stVFrame.u64VirAddr[2]; // 2: Image data virtual address

    pstSrc->au64PhyAddr[0] = srcFrame->stVFrame.u64PhyAddr[0];
    pstSrc->au64PhyAddr[1] = srcFrame->stVFrame.u64PhyAddr[1];
    pstSrc->au64PhyAddr[2] = srcFrame->stVFrame.u64PhyAddr[2]; // 2: Image data physical address

    pstSrc->au32Stride[0] = srcFrame->stVFrame.u32Stride[0];
    pstSrc->au32Stride[1] = srcFrame->stVFrame.u32Stride[1];
    pstSrc->au32Stride[2] = srcFrame->stVFrame.u32Stride[2]; // 2: Image data span

    pstSrc->u32Width = srcFrame->stVFrame.u32Width;
    pstSrc->u32Height = srcFrame->stVFrame.u32Height;

    pstDst->enType = IVE_IMAGE_TYPE_U8C3_PACKAGE;
    pstDst->u32Width = pstSrc->u32Width;
    pstDst->u32Height = pstSrc->u32Height;
    pstDst->au32Stride[0] = pstSrc->au32Stride[0];
    pstDst->au32Stride[1] = 0;
    pstDst->au32Stride[2] = 0; // 2: Image data span
}

static HI_S32 yuvFrame2rgb(VIDEO_FRAME_INFO_S *srcFrame, IPC_IMAGE *dstImage)
{
    IVE_HANDLE hIveHandle;
    HI_S32 s32Ret = 0;
    stCscCtrl.enMode = IVE_CSC_MODE_PIC_BT709_YUV2RGB; // IVE_CSC_MODE_VIDEO_BT601_YUV2RGB
    IveImageParamCfg(&pstSrc, &pstDst, srcFrame);

    s32Ret = HI_MPI_SYS_MmzAlloc_Cached(&pstDst.au64PhyAddr[0], (void **)&pstDst.au64VirAddr[0],
        "User", HI_NULL, pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        SAMPLE_PRT("HI_MPI_SYS_MmzFree err\n");
        return s32Ret;
    }

    s32Ret = HI_MPI_SYS_MmzFlushCache(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0],
        pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        return s32Ret;
    }
    // 3: multiple
    memset_s((void *)pstDst.au64VirAddr[0], pstDst.u32Height*pstDst.au32Stride[0] * 3,
        0, pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    HI_BOOL bInstant = HI_TRUE;

    s32Ret = HI_MPI_IVE_CSC(&hIveHandle, &pstSrc, &pstDst, &stCscCtrl, bInstant);
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        return s32Ret;
    }

    if (HI_TRUE == bInstant) {
        HI_BOOL bFinish = HI_TRUE;
        HI_BOOL bBlock = HI_TRUE;
        s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
        while (HI_ERR_IVE_QUERY_TIMEOUT == s32Ret) {
            usleep(100); // 100: usleep time
            s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
        }
    }
    dstImage->u64PhyAddr = pstDst.au64PhyAddr[0];
    dstImage->u64VirAddr = pstDst.au64VirAddr[0];
    dstImage->u32Width = pstDst.u32Width;
    dstImage->u32Height = pstDst.u32Height;

    return HI_SUCCESS;
}

static HI_S32 frame2Mat(VIDEO_FRAME_INFO_S *srcFrame, Mat &dstMat)
{
    HI_U32 w = srcFrame->stVFrame.u32Width;
    HI_U32 h = srcFrame->stVFrame.u32Height;
    int bufLen = w * h * 3;
    HI_U8 *srcRGB = NULL;
    IPC_IMAGE dstImage;
    if (yuvFrame2rgb(srcFrame, &dstImage) != HI_SUCCESS) {
        SAMPLE_PRT("yuvFrame2rgb err\n");
        return HI_FAILURE;
    }
    srcRGB = (HI_U8 *)dstImage.u64VirAddr;
    dstMat.create(h, w, CV_8UC3);
    memcpy_s(dstMat.data, bufLen * sizeof(HI_U8), srcRGB, bufLen * sizeof(HI_U8));
    HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));
    return HI_SUCCESS;
}

void frame2Mat1(VIDEO_FRAME_INFO_S *srcFrame, Mat &dstMat)
{
    HI_U32 w = srcFrame->stVFrame.u32Width;
    HI_U32 h = srcFrame->stVFrame.u32Height;
    int bufLen = w * h * 3;
    HI_U8 *srcRGB = NULL;
    IPC_IMAGE dstImage;
    if (yuvFrame2rgb(srcFrame, &dstImage) != HI_SUCCESS) {
        SAMPLE_PRT("yuvFrame2rgb err\n");
    }
    srcRGB = (HI_U8 *)dstImage.u64VirAddr;
    dstMat.create(h, w, CV_8UC3);
    memcpy_s(dstMat.data, bufLen * sizeof(HI_U8), srcRGB, bufLen * sizeof(HI_U8));
    HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));

}

HI_S32 Human_detect::HumanDetectLoad(uintptr_t* model)
{
    HI_S32 ret = 1;
    *model = 1;
    SAMPLE_PRT("HumanDetectLoad success\n");

    return ret;
}

HI_S32 Human_detect::HumanDetectUnload(uintptr_t model)
{
    model = 0;

    return HI_SUCCESS;
}

int delayedStrlen(const char* str) {
    int length = 0;
    while (*str++) {
        length++;
    }
    return length;
}

//修改
//图像读取和串口发送

HI_S32 Human_detect::tuxduqu(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    printf("1");
    int ret = 0;
    Mat image;
    frame2Mat(srcFrm, image);
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }
    bool result =imwrite("output.jpg", image);

    const char* filename = "output.jpg";
    char* message = jpegToBase64(filename);
  
    int totalLength = strlen(message); 

  
    int numArrays = (totalLength + 3999) / 4000;
    int lastArraySize = totalLength % 4000;
    
    char** arrays = (char**)malloc(numArrays * sizeof(char*));  

  
    for (int i = 0; i < numArrays; i++) {
        int arraySize = (i == numArrays - 1) ? lastArraySize : 4000;
        arrays[i] = (char*)malloc(arraySize + 1);
    }
    printf("3");
    char** chunks = (char**)malloc(numArrays * sizeof(char*));  


    for (int i = 0; i < numArrays; i++) {
        int arraySize = (i == numArrays - 1) ? lastArraySize : 4000;
        chunks[i] = (char*)malloc(arraySize + 1);
        strncpy(chunks[i], message + i * 4000, arraySize);
        chunks[i][arraySize] = '\0';
        strcpy(arrays[i], chunks[i]);
    }
     int i =numArrays;
    



   

    char messagefirst[] = "开始";
    sendingmessage(messagefirst);


     for (int i = 0; i < numArrays; i++) {
   
    sendingmessage(arrays[i]);
    printf("现在是第%d组数据",i);
    }

    char messageend[]="结束";
    sendingmessage(messageend);

    close(uartFd);
    uartFd = 0;
    


    
    for (int i = 0; i < numArrays; i++) {
        free(chunks[i]);
        free(arrays[i]) ;
    }
    free(chunks);
    free(arrays);

    return ret;
}


HI_S32 Human_detect::mxtl(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{

    int ret = 0;
    Mat image;
    frame2Mat(srcFrm, image);
    if (image.size == 0) 
    {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }

    FastestDet FastestDet_model(0.8, 0.35);
	FastestDet_model.detect(image,dstFrm);

    return ret;
}


HI_S32 Human_detect::HumanDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)model;
    int ret = 0;
    RectBox boxs[32] = {0}; // 32: Human_OBJ_MAX
    int j = 0;

    Mat image;
    frame2Mat(srcFrm, image);
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }

    Mat src = image;
    Mat src1 = src.clone();
    Mat dst, edge, gray, hsv;

    dst.create(src1.size(), src1.type()); // Create a matrix of the same type and size as src (dst)

    /*
     * cvtColor运算符用于将图像从一个颜色空间转换到另一个颜色空间
     * The cvtColor operator is used to convert an image from one color space to another color space
     */
    cvtColor(src1, hsv, COLOR_BGR2HSV); // Convert original image to HSV image

    /*
     * 二值化hsv图像，这里是对绿色背景进行二值化，
     * 这个参数可以根据需要调整
     *
     * Binarize the hsv image, here is to binarize the green background,
     * this parameter can be adjusted according to requirements
     */
    inRange(hsv, Scalar(31, 82, 68), Scalar(65, 248, 255), gray); // 31: B, 82: G, 68:R / 65: B, 248:G, 255:R

    /*
     * 使用canny算子进行边缘检测
     * Use canny operator for edge detection
     */
    Canny(gray, gray, 3, 9, 3); // 3: threshold1, 9: threshold2, 3: apertureSize
    vector<vector<Point>> contours;
    findContours(gray, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE, Point());
    SAMPLE_PRT("contours.size():%d\n", contours.size());

    for (int i = 0; i < (int)contours.size(); i++) {
        if (contours.size() > 40) { // 40: contours.size() extremes
            continue;
        }

        Rect ret1 = boundingRect(Mat(contours[i]));
        ret1.x -= 5; // 5: x coordinate translation
        ret1.y -= 5; // 5: y coordinate translation
        ret1.width += 10; // 10: Rectangle width plus 10
        ret1.height += 10; // 10: Rectangle height plus 10

        // 20: Rectangle width and height pixel extremes
        if ((ret1.width > 20) && (ret1.height > 20)) {
            boxs[j].xmin = ret1.x * 3; // 3: optimized value
            boxs[j].ymin = (int)(ret1.y * 2.25); // 2.25: optimized value
            boxs[j].xmax = boxs[j].xmin + ret1.width * 3; // 3: optimized value
            boxs[j].ymax = boxs[j].ymin + (int)ret1.height * 2.25; // 2.25: optimized value
            j++;
        }
    }
    // 25: detect boxesNum
    if (j > 0 && j <= 25) {
        SAMPLE_PRT("box num:%d\n", j);
        MppFrmDrawRects(dstFrm, boxs, j, RGB888_RED, 2); // 2: DRAW_RETC_THICK
    }

    return ret;
}