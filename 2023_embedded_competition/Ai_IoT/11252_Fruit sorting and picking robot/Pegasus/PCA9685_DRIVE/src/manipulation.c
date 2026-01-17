#include <math.h>
#include <stdio.h>
#include <string.h>
#include "mymath.h"
#include "manipulation.h"
#include "PCA9685.h"


float angles[20][7]={0};
int n=0;

void Kinematic_Analysis(float X,float Y,float Z)
{
	n=0;
	float j1,j4,j2,j3;                      //1-4关节角度
	float L,H;	             //L =a2*sin(j2) + a3*sin(j2 + j3);H = a2*cos(j2) + a3*cos(j2 + j3);
	float j_all;	                             //j2,j3,j4之和
	float len,high;                       //机械臂投影的长度和高度
	

	float Cosj3,Sinj3;                   //保存cosj3和sinj3的值
	float Cosj2,Sinj2;
	float K1,K2;
	float x1,y1,z1;  	             //验证所得逆解的正确性

	int i;
	
	if (X == 0) 
	    j1=90;
	else 
	    j1 = atan((Y+P)/X)*(57.3);

	for(i=0;i<=180;i++)
	{	
		j_all = PI*i/180;

		len = sqrt((Y+P)*(Y+P)+X*X);
		high = Z;
			
		L = len	- a4*mysin(j_all);
		H = high - a4*mycos(j_all) - a1;
		
		Cosj3 = (L*L+H*H-a2*a2-a3*a3)/(2*a2*a3);
		Sinj3 = sqrt(1-Cosj3*Cosj3);
		
		j3 = atan(Sinj3/Cosj3)*57.3;
		
		K2 = a3*mysin(j3/57.3);
		K1 = a2+a3*mycos(j3/57.3);
		
		Cosj2 = (K2*L+K1*H)/(K1*K1+K2*K2);
		Sinj2 = sqrt(1-Cosj2*Cosj2);
		
		j2 = atan(Sinj2/Cosj2)*57.3;
		j4 = j_all*57.3- j2 - j3;
		
		if(j2>=-90 && j3>=-90 && j4>=-45 && j2<=90 && j3<=90 && j4<=135)
		{
			x1=(a2*mysin(j2/57.3)+a3*mysin((j2/57.3)+(j3/57.3))+a4*mysin((j2/57.3)+(j3/57.3)+(j4/57.3)))*mycos(j1/57.3);
			y1=(a2*mysin(j2/57.3)+a3*mysin((j2/57.3)+(j3/57.3))+a4*mysin((j2/57.3)+(j3/57.3)+(j4/57.3)))*mysin(j1/57.3);
			z1=a1+a2*mycos(j2/57.3)+a3*mycos((j2/57.3)+(j3/57.3))+a4*mycos((j2/57.3)+(j3/57.3)+(j4/57.3));
			if(fabs(x1-X)<0.01 && fabs(y1-Y)<0.01 && fabs(z1-Z)<0.01)
			{
				n=n+1;
				angles[n][1]=j1;
				angles[n][2]=j2;
				angles[n][3]=j3;
				angles[n][4]=j4;
				printf("j1:%f,j2:%f\nj3:%f,j4:%f\n",j1,j2,j3,j4);
				printf("x:%f,y:%f,z:%f\n",x1,y1,z1);
				printf("\n");
			}
		}
    } 

	printf("have%d\n\n",n);
	n=(n+1)/2;
	printf("best:  j1:%f,j2:%f,j3:%f,j4:%f\n",angles[n][1],angles[n][2],angles[n][3],angles[n][4]);  
}

void grasp_manipulation(float X,float Y,float Z)
{
	uint8_t angle1,angle2,angle3,angle4,angle5,angle6;
	Kinematic_Analysis(X,Y,Z);
	for(angle1=1;angle1<angles[n][1];angle1+=1)
    {
        setAngle(1,15+angle1);
        usleep(10000);
    }

    if(angles[n][4]>=0)
        for(angle4=1;angle4<angles[n][4];angle4+=1)
        {
            setAngle(4,90+angle4); 
            usleep(10000);
        }
    else
        for(angle4=-1;angle4>angles[n][4];angle4-=1)
        {
            setAngle(4,90+angle4);
            usleep(10000);
        }
    
    if(angles[n][3]>=0)
        for(angle3=1;angle3<angles[n][3];angle3+=1)
        {
            setAngle(3,105-angle3);
            usleep(10000);
        }
    else
        for(angle3=-1;angle3>angles[n][3];angle3-=1)
        {
            setAngle(3,105-angle3);
            usleep(10000);
        }
    
    if(angles[n][2]>=0)
        for(angle2=1;angle2<angles[n][2];angle2+=1)
        {
            setAngle(2,angle2);
            usleep(10000);
        }
    else
	{
        for(angle2=-1;angle2>angles[n][2];angle2-=1)
        {
            setAngle(2,angle2);
            usleep(10000);
        }
	}

	/*for(angle6=1;angle6<80;angle6+=1)
    {
        setAngle(6,angle6);
        usleep(10000);
    }*/
	printf("angle1:%d  angle2:%d  angle3:%d  angle4:%d",angle1,angle2,angle3,angle4);
}

void put_manipulation(float X,float Y,float Z)
{
	uint8_t angle1,angle2,angle3,angle4,angle5,angle6;
	Kinematic_Analysis(X,Y,Z);
	for(angle1=1;angle1<angles[n][1];angle1+=1)
    {
        setAngle(1,15+angle1);
        usleep(10000);
    }

    if(angles[n][4]>=0)
        for(angle4=1;angle4<angles[n][4];angle4+=1)
        {
            setAngle(4,90+angle4);
            usleep(10000);
        }
    else
        for(angle4=-1;angle4>angles[n][4];angle4-=1)
        {
            setAngle(4,90+angle4);
            usleep(10000);
        }
    
    if(angles[n][3]>=0)
        for(angle3=1;angle3<angles[n][3];angle3+=1)
        {
            setAngle(3,105-angle3);
            usleep(10000);
        }
    else
        for(angle3=-1;angle3>angles[n][3];angle3-=1)
        {
            setAngle(3,105-angle3);
            usleep(10000);
        }
    
    if(angles[n][2]>=0)
        for(angle2=1;angle2<angles[n][2];angle2+=1)
        {
            setAngle(2,angle2);
            usleep(10000);
        }
    else
	{
        for(angle2=-1;angle2>angles[n][2];angle2-=1)
        {
            setAngle(2,angle2);
            usleep(10000);
        }
	}
	setAngle(6,10);
	printf("angle1:%d  angle2:%d  angle3:%d  angle4:%d  angle6:%d",angle1,angle2,angle3,angle4,10);
}