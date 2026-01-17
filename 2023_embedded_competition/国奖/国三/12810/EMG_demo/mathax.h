#ifndef MATHAX_H
#define MATHAX_H

#include <math.h>
#include <libm.h>

#define N 1000
#define PI 3.141593
#define size_x 512  /*输入序列的大小，在本程序中仅限2的次幂*/

typedef struct {
   float EMG_STD ;//标准差
   float EMG_IEMG ;//肌电积分值
   float EMG_MPF ;//平均功率谱
} EMG_features;

typedef struct {
	float real;
	float img;
}complex;

complex x[N], * W; /*输入序列,变换核*/

float sumarry(float array[], int size) //数组相加
{
	float sum = 0;
	for (int i = 0; i < size; i++) {
		sum += array[i];
	}
	return sum;
}

void zero(float result[])//数组归零
{
    for (int i0 = 0; i0 < 500; i0++) {
        result[i0] =0;
    }
}

void ConectArry(float data[], float result[] ,int cnt)//数组连接
{
    for (int i0 = 0; i0 < 10; i0++) {
        result[10*(cnt-1)+i0] = data[i0];
    }
}

void add(complex a, complex b, complex* c)  //复数加法的定义
{
	c->real = a.real + b.real;
	c->img = a.img + b.img;
}


void mul(complex a, complex b, complex* c)  //复数乘法的定义
{
	c->real = a.real * b.real - a.img * b.img;
	c->img = a.real * b.img + a.img * b.real;
}


void sub(complex a, complex b, complex* c)  //复数减法的定义
{
	c->real = a.real - b.real;
	c->img = a.img - b.img;
}

/*变址计算，将x(n)码位倒置*/
void change(void)
{
	complex temp;
	unsigned short i = 0, j = 0, k = 0;
	double t;
	for (i = 0; i < size_x; i++)
	{
		k = i; j = 0;
		t = (log10(size_x) / log10(2));
		while ((t--) > 0)    //利用按位与以及循环实现码位颠倒
		{
			j = j << 1;
			j |= (k & 1);
			k = k >> 1;
		}
		if (j > i)    //将x(n)的码位互换
		{
			temp = x[i];
			x[i] = x[j];
			x[j] = temp;
		}
	}
	//output();
}

/*初始化变换核，定义一个变换核，相当于旋转因子WAP*/
void initW(void)
{
	int i;
	W = (complex*)malloc(sizeof(complex) * size_x);  //生成变换核
	for (i = 0; i < size_x; i++)
	{
		W[i].real = cos(2 * PI / size_x * i);   //用欧拉公式计算旋转因子
		W[i].img = -1 * sin(2 * PI / size_x * i);
	}
}

/*快速傅里叶变换*/
void fft(void)
{
	int i = 0, j = 0, k = 0, l = 0;
	complex up, down, product;
	change();  //调用变址函数
	for (i = 0; i < log10(size_x) / log10(2); i++)        /*一级蝶形运算 stage */
	{
		l = 1 << i;
		for (j = 0; j < size_x; j += 2 * l)     /*一组蝶形运算 group,每个group的蝶形因子乘数不同*/
		{
			for (k = 0; k < l; k++)        /*一个蝶形运算 每个group内的蝶形运算*/
			{
				mul(x[j + k + l], W[size_x * k / 2 / l], &product);
				add(x[j + k], product, &up);
				sub(x[j + k], product, &down);
				x[j + k] = up;
				x[j + k + l] = down;
			}
		}
	}
}



//特征提取
EMG_features Featurextr(float input_data[],int input_length){
	EMG_features FEA;
	system("cls");
    //int input_length = sizeof(input_data) / sizeof(input_data[0]);
    float sum = sumarry(input_data, input_length);
	float ave = sum / input_length;
	
	for (int i=0;i< input_length;i++)
	{
	 FEA.EMG_IEMG+=
	 FEA.EMG_STD+= (input_data[i] - ave) * (input_data[i] - ave);
	}
	FEA.EMG_IEMG= ave;
	FEA.EMG_STD = sqrt(FEA.EMG_STD / input_length);
	
	for (int i = 0; i < input_length; i++) {
		x[i].real = input_data[i];
		x[i].img = 0;
	}
	for (int i = input_length; i < size_x; i++) {
		x[i + input_length].real = 0;
		x[i + input_length].img = 0;
	}
	initW();//调用变换核
	fft();//调用快速傅里叶变换
	float amp[size_x];
	for (int i = 0; i < size_x; i++) {
		amp[i] = x[i].real * x[i].real + x[i].img * x[i].img;
		FEA.EMG_MPF+=amp[i];
		}
	FEA.EMG_MPF = FEA.EMG_MPF / size_x;
	return FEA;
}





















#endif