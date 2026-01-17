#include<stdio.h>
#include<string.h>
#include<stdlib.h>

//7.16 完成MQTT传输测试 调用下列三个Get函数即可读取数据，记得在调用之后执行init函数清除
// 此功能不需线程

//本文件输出从微信小程序读入的四个参数：目标行，目标列，书号；以及借书与否
int Pos_Row,Pos_Column;
int BookNo;

int iot_Get_Row()
{
    return Pos_Row;
}
void iot_init_Row()
{
   Pos_Row=0;
}
int iot_Get_Column()
{
    return Pos_Column;
}
void iot_init_Column()
{
    Pos_Column=0;
}
int iot_Get_BookNo()
{
    return BookNo;
}
void iot_init_BookNo()
{
    BookNo=0;
}


char BookNo_char[10];

//调用test时，依据返回值判断当前读到什么信息
// 调用格式：
    //  a=test(msg->payload);//这里的两个参数应该从iot_main获取
//      if(a==1).....
//      else if(a==2)....
//      else ......
// 1：借书/还书申请
// 2.导航信息，应该调用Get相关函数读取书号，并导航
// 3.请求帮助信息，调用对应Get函数获取目标点位置信息，并导航
int test(char* msg1)
{
    if(strstr(msg1,"BookNo"))//导航查找书号{"inputText_BookNo":"12345678"}{"inputText_BookNo":"14785236"}
    {
        BookNo_char[0]=msg1[21];
        BookNo_char[1]=msg1[22];
        BookNo_char[2]=msg1[23];
        BookNo_char[3]=msg1[24];
        BookNo_char[4]=msg1[25];
        BookNo_char[5]=msg1[26];
        BookNo_char[6]=msg1[27];
        BookNo_char[7]=msg1[28];

        BookNo=atoi(BookNo_char);//STL char转int
        return 2;
    }
    else if(strstr(msg1,"Follow"))
    {
        return 1;
    }
    else if(strstr(msg1,"Pos_Row")||strstr(msg1,"Pos_Column"))//导航至目标位置{"inputText_Pos_Column":"7","inputText_Pos_Row":"3"}
    {
        Pos_Column=msg1[25]-'0';
        Pos_Row=msg1[49]-'0';
        return 3;
    }
}