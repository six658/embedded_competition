#include <Robot.h>
#include "Kinematics.h"
#include <MatrixMath.h>
#define N 4

#define pi4 0.78539816325  //pi/4

#define l1 34         //腿部连杆1
#define l2 43.51      //腿部连杆2
#define l3 93.07      //腿部连杆3

#define ll 94.93715   //身体斜线一半
#define lm 50.8       //身体中间横线一半

#define jointnum 5
float stepx = 5;
float stepz = 10;
//关节变量
float theta[6][3] = {
  0.0 ,0.0, 0.0,
  0.0 ,0.0, 0.0,
  0.0 ,0.0, 0.0,
  0.0 ,0.0, 0.0,
  0.0 ,0.0, 0.0,
  0.0 ,0.0, 0.0
};
//Endpose_3,这个点是foot相对于leg根部的坐标
float Endpose_3[6][4][1]=
{
  0.0 ,0.0 ,0.0 , 1.0,
  0.0 ,0.0 ,0.0 , 1.0,
  0.0 ,0.0 ,0.0 , 1.0,
  0.0 ,0.0 ,0.0 , 1.0,
  0.0 ,0.0 ,0.0 , 1.0,
  0.0 ,0.0 ,0.0 , 1.0
};

float theta_r[3];
//leg根部到foot的逆矩阵
mtx_type Base_footM[6][4][4];
mtx_type Base_legM[6][4][4];
mtx_type Leg_footM[6][4][4];

//六条腿的运动学模型(MDH参数法)
Kinematics kinRmLeg(jointnum);
Kinematics kinRfLeg(jointnum);
Kinematics kinLfLeg(jointnum);
Kinematics kinLmLeg(jointnum);
Kinematics kinLbLeg(jointnum);
Kinematics kinRbLeg(jointnum);

Baize_H1mini baize;

void printBaizeFootPoint()
{
  kinRmLeg.forwardMDH();
  kinRfLeg.forwardMDH();
  kinLfLeg.forwardMDH();
  kinLmLeg.forwardMDH();
  kinLbLeg.forwardMDH();
  kinRbLeg.forwardMDH();
  
  kinRmLeg.PrintEnd_effectorPoint();
  kinRfLeg.PrintEnd_effectorPoint();
  kinLfLeg.PrintEnd_effectorPoint();
  kinLmLeg.PrintEnd_effectorPoint();
  kinLbLeg.PrintEnd_effectorPoint();
  kinRbLeg.PrintEnd_effectorPoint();
}

void printBaseFootpose()
{
  char buffer[50]; // Adjust the size based on your needs
  for(int i=0;i<6;i++)
  {
    Serial.print("Leg Base_footPoint:");
    Serial.print("|");
    snprintf(buffer, sizeof(buffer), " x: %-9.2f y: %-9.2f z: %-9.2f ", Base_footM[i][0][3], Base_footM[i][1][3], Base_footM[i][2][3]);
    Serial.print(buffer);
    Serial.println(); 
  }
}

void printLegFootpose()
{
  char buffer[50]; // Adjust the size based on your needs
  for(int i=0;i<6;i++)
  {
    Serial.print("Leg End_effectorPoint:");
    Serial.print("|");
    snprintf(buffer, sizeof(buffer), " x: %-9.2f y: %-9.2f z: %-9.2f ", Endpose_3[i][0][0], Endpose_3[i][1][0], Endpose_3[i][2][0]);
    Serial.print(buffer);
    Serial.println(); 
  }
}

//求Endpose_3,这个点是foot相对于leg根部的坐标
void CalEndpose_3()
{
  //首先找到leg根部到baselink矩阵，赋值给Base_legM
  Matrix.Copy((mtx_type*)kinRmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[0]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[1]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[2]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[3]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[4]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[5]);//B=A;齐次矩阵赋值
  
  //然后求leg根部到baselink逆矩阵
  Matrix.Invert((mtx_type*)Base_legM[0], N);
  Matrix.Invert((mtx_type*)Base_legM[1], N);
  Matrix.Invert((mtx_type*)Base_legM[2], N);
  Matrix.Invert((mtx_type*)Base_legM[3], N);
  Matrix.Invert((mtx_type*)Base_legM[4], N);
  Matrix.Invert((mtx_type*)Base_legM[5], N);

  //然后逆矩阵右边乘以MatrixOb,得到的就是foot到leg根部的矩阵
  //C=A*B;
  //Multiply(mtx_type* A, mtx_type* B, int m, int p, int n, mtx_type* C)
  //Leg_footM = Base_legM-1 *(Base_legM * Leg_FootM) = Base_legM-1 * Base_FootM
  Matrix.Multiply((mtx_type*)Base_legM[0], (mtx_type*)kinRmLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[0]);
  Matrix.Multiply((mtx_type*)Base_legM[1], (mtx_type*)kinRfLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[1]);
  Matrix.Multiply((mtx_type*)Base_legM[2], (mtx_type*)kinLfLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[2]);
  Matrix.Multiply((mtx_type*)Base_legM[3], (mtx_type*)kinLmLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[3]);
  Matrix.Multiply((mtx_type*)Base_legM[4], (mtx_type*)kinLbLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[4]);
  Matrix.Multiply((mtx_type*)Base_legM[5], (mtx_type*)kinRbLeg.MatrixOb[4], N, N, N, (mtx_type*)Leg_footM[5]);

  //foot到leg根部的齐次矩阵里面最后一列就是坐标了
  for(int i=0;i<6;i++)
  {
    Endpose_3[i][0][0] = Leg_footM[i][0][3];//x
    Endpose_3[i][1][0] = Leg_footM[i][1][3];//y
    Endpose_3[i][2][0] = Leg_footM[i][2][3];//z
    Endpose_3[i][3][0] = 1.0;
  }
//  printLegFootpose();
  //根据坐标逆解关节变量，OK了。
  float zuobiao1[3];
  zuobiao1[0] = Endpose_3[0][0][0];
  zuobiao1[1] = Endpose_3[0][1][0];
  zuobiao1[2] = Endpose_3[0][2][0];

  ik4(zuobiao1);
  ik4(zuobiao1);
  ik4(zuobiao1);
  ik4(zuobiao1);
  ik4(zuobiao1);
  ik4(zuobiao1);
  
}

//机械臂逆运动学，传入参数为zuobiao[3]，目标的xyz三个坐标，
//解算结果存储在theta_r[0]，theta_r[1]，theta_r[2]这三个变量中,根据Oa4坐标逆解
void ik4(float zuobiao[3]){
  float x3,y3,z3;
  float x1,y1,z1,P1P3_2,P1P3,P321;
  float P210,P213,P310,P3P0_2,P3P0;//P3P0_2是P3P0的平方P310是角P310
  x3 = zuobiao[0];
  y3 = zuobiao[1];
  z3 = zuobiao[2];

  //先求θ1
  theta_r[0] = atan(y3/x3);
  //再求θ3
  x1 = l1 * cos(theta_r[0]);
  y1 = l1 * sin(theta_r[0]);
  z1 = 0.0;
  P1P3_2 = (x3-x1)*(x3-x1)+(y3-y1)*(y3-y1)+(z3-z1)*(z3-z1);
  P1P3 = sqrt(P1P3_2);
  P321=acos((l2*l2+l3*l3-P1P3_2)/(2*l2*l3));
  theta_r[2] = P321-PI/2;
  
  //最后再求θ2
  P213=asin((l3/P1P3)*sin(P321));
  P3P0_2=x3*x3+y3*y3+z3*z3;
  P3P0 = sqrt(P3P0_2);
  P310 = acos((l1*l1+P1P3_2-P3P0_2)/(2*l1*P1P3));
  theta_r[1] = P213 + P310 - PI;
  
//  Serial.print("theta_r1:");
//  Serial.print(theta_r[0]);
//  Serial.print("   ");
//  Serial.print("theta_r2:");
//  Serial.print(theta_r[1]);
//  Serial.print("   ");
//  Serial.print("theta_r3:");
//  Serial.println(theta_r[2]);  
  
}

void Baizeh1mini_forward_k()
{
  //正运动学
  kinRmLeg.forwardMDH();
  kinRfLeg.forwardMDH();
  kinLfLeg.forwardMDH();
  kinLmLeg.forwardMDH();
  kinLbLeg.forwardMDH();
  kinRbLeg.forwardMDH();
  //得到每条腿foot到base的齐次矩阵
  Matrix.Copy((mtx_type*)kinRmLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[0]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRfLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[1]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLfLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[2]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLmLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[3]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLbLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[4]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRbLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[5]);//B=A;齐次矩阵赋值

  float t = 2.0*PI*3.0/20.0;
  float x=stepx*(t-sin(t));
  float z=stepz*(1-cos(t));
  //右中腿
  Base_footM[0][0][0] += x;
  Base_footM[0][1][0] += 0.0;
  Base_footM[0][2][0] += z;
  Serial.print("x:");
  Serial.println(Base_footM[0][0][0]);

  Base_footM[1][0][0] += x;
  Base_footM[1][1][0] += 0.0;
  Base_footM[1][2][0] += z;

  Base_footM[2][0][0] += x;
  Base_footM[2][1][0] += 0.0;
  Base_footM[2][2][0] += z;

  Base_footM[3][0][0] += x;
  Base_footM[3][1][0] += 0.0;
  Base_footM[3][2][0] += z;

  Base_footM[4][0][0] += x;
  Base_footM[4][1][0] += 0.0;
  Base_footM[4][2][0] += z;

  Base_footM[5][0][0] += x;
  Base_footM[5][1][0] += 0.0;
  Base_footM[5][2][0] += z;

  //首先找到leg根部到baselink矩阵，赋值给Base_legM
  Matrix.Copy((mtx_type*)kinRmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[0]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[1]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[2]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[3]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[4]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[5]);//B=A;齐次矩阵赋值
  
  //然后求leg根部到baselink逆矩阵
  Matrix.Invert((mtx_type*)Base_legM[0], N);
  Matrix.Invert((mtx_type*)Base_legM[1], N);
  Matrix.Invert((mtx_type*)Base_legM[2], N);
  Matrix.Invert((mtx_type*)Base_legM[3], N);
  Matrix.Invert((mtx_type*)Base_legM[4], N);
  Matrix.Invert((mtx_type*)Base_legM[5], N);

  //然后逆矩阵右边乘以MatrixOb,得到的就是foot到leg根部的矩阵
  //C=A*B;
  //Multiply(mtx_type* A, mtx_type* B, int m, int p, int n, mtx_type* C)
  //Leg_footM = Base_legM-1 *(Base_legM * Leg_FootM) = Base_legM-1 * Base_FootM
  Matrix.Multiply((mtx_type*)Base_legM[0], (mtx_type*)Base_footM[0], N, N, N, (mtx_type*)Leg_footM[0]);
  Matrix.Multiply((mtx_type*)Base_legM[1], (mtx_type*)Base_footM[1], N, N, N, (mtx_type*)Leg_footM[1]);
  Matrix.Multiply((mtx_type*)Base_legM[2], (mtx_type*)Base_footM[2], N, N, N, (mtx_type*)Leg_footM[2]);
  Matrix.Multiply((mtx_type*)Base_legM[3], (mtx_type*)Base_footM[3], N, N, N, (mtx_type*)Leg_footM[3]);
  Matrix.Multiply((mtx_type*)Base_legM[4], (mtx_type*)Base_footM[4], N, N, N, (mtx_type*)Leg_footM[4]);
  Matrix.Multiply((mtx_type*)Base_legM[5], (mtx_type*)Base_footM[5], N, N, N, (mtx_type*)Leg_footM[5]);

  //foot到leg根部的齐次矩阵里面最后一列就是坐标了
  for(int i=0;i<6;i++)
  {
    Endpose_3[i][0][0] = Leg_footM[i][0][3];//x
    Endpose_3[i][1][0] = Leg_footM[i][1][3];//y
    Endpose_3[i][2][0] = Leg_footM[i][2][3];//z
    Endpose_3[i][3][0] = 1.0;
  }
  //根据坐标逆解关节变量，OK了。
  //右中腿
  float zuobiao1[3];
  zuobiao1[0] = Endpose_3[0][0][0];
  zuobiao1[1] = Endpose_3[0][1][0];
  zuobiao1[2] = Endpose_3[0][2][0];
  ik4(zuobiao1);
  baize.Servo_r[0] = theta_r[0]*180.0/PI;
  baize.Servo_r[1] = theta_r[1]*180.0/PI;
  baize.Servo_r[2] = theta_r[2]*180.0/PI;
  //右前腿
  zuobiao1[0] = Endpose_3[1][0][0];
  zuobiao1[1] = Endpose_3[1][1][0];
  zuobiao1[2] = Endpose_3[1][2][0];
  ik4(zuobiao1);
  baize.Servo_r[3] = theta_r[0]*180.0/PI;
  baize.Servo_r[4] = theta_r[1]*180.0/PI;
  baize.Servo_r[5] = theta_r[2]*180.0/PI;

  //左前腿
  zuobiao1[0] = Endpose_3[2][0][0];
  zuobiao1[1] = Endpose_3[2][1][0];
  zuobiao1[2] = Endpose_3[2][2][0];
  ik4(zuobiao1);
  baize.Servo_r[6] = theta_r[0]*180.0/PI;
  baize.Servo_r[7] = theta_r[1]*180.0/PI;
  baize.Servo_r[8] = theta_r[2]*180.0/PI;

  //左中腿
  zuobiao1[0] = Endpose_3[3][0][0];
  zuobiao1[1] = Endpose_3[3][1][0];
  zuobiao1[2] = Endpose_3[3][2][0];
  ik4(zuobiao1);
  baize.Servo_r[9] = theta_r[0]*180.0/PI;
  baize.Servo_r[10] = theta_r[1]*180.0/PI;
  baize.Servo_r[11] = theta_r[2]*180.0/PI;

  //左后腿
  zuobiao1[0] = Endpose_3[4][0][0];
  zuobiao1[1] = Endpose_3[4][1][0];
  zuobiao1[2] = Endpose_3[4][2][0];
  ik4(zuobiao1);
  baize.Servo_r[12] = theta_r[0]*180.0/PI;
  baize.Servo_r[13] = theta_r[1]*180.0/PI;
  baize.Servo_r[14] = theta_r[2]*180.0/PI;

  //左后腿
  zuobiao1[0] = Endpose_3[5][0][0];
  zuobiao1[1] = Endpose_3[5][1][0];
  zuobiao1[2] = Endpose_3[5][2][0];
  ik4(zuobiao1);
  baize.Servo_r[15] = theta_r[0]*180.0/PI;
  baize.Servo_r[16] = theta_r[1]*180.0/PI;
  baize.Servo_r[17] = theta_r[2]*180.0/PI;
  
}



void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);

  kinRmLeg.AddJointMDH( 0.0 , 0.0, -PI/2, 0.0 );
  kinRmLeg.AddJointMDH( 0.0 , lm ,  0.0 , 0.0 );
  kinRmLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinRmLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinRmLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );

  kinRfLeg.AddJointMDH( 0.0 , 0.0, -0.4437, 0.0 );
  kinRfLeg.AddJointMDH( 0.0 , ll , -0.3416, 0.0 );
  kinRfLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinRfLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinRfLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );

  kinLfLeg.AddJointMDH( 0.0 , 0.0, 0.4437 , 0.0 );
  kinLfLeg.AddJointMDH( 0.0 , ll , 0.3416 , 0.0 );
  kinLfLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinLfLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinLfLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );

  kinLmLeg.AddJointMDH( 0.0 , 0.0,  PI/2, 0.0 );
  kinLmLeg.AddJointMDH( 0.0 , lm ,  0.0 , 0.0 );
  kinLmLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinLmLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinLmLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );

  kinLbLeg.AddJointMDH( 0.0 , 0.0, 2.6978 , 0.0 );
  kinLbLeg.AddJointMDH( 0.0 , ll ,-0.3416 , 0.0 );
  kinLbLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinLbLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinLbLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );

  kinRbLeg.AddJointMDH( 0.0 , 0.0, 3.5853 , 0.0 );
  kinRbLeg.AddJointMDH( 0.0 , ll , 0.3416 , 0.0 );
  kinRbLeg.AddJointMDH( PI/2, l1 ,  0.0 , 0.0 );
  kinRbLeg.AddJointMDH( 0.0 , l2 , -PI/2, 0.0 );
  kinRbLeg.AddJointMDH( 0.0 , l3 ,  0.0 , 0.0 );
  

  baize.Jointservo[0] = 3;baize.Jointservo[1] = 4;baize.Jointservo[2] = 5;
  baize.Jointservo[3] = 13;baize.Jointservo[4] = 14;baize.Jointservo[5] = 15;
  baize.Jointservo[6] = 29;baize.Jointservo[7] = 30;baize.Jointservo[8] = 31;
  baize.Jointservo[9] = 19;baize.Jointservo[10] = 20;baize.Jointservo[11] = 21;
  baize.Jointservo[12] = 16;baize.Jointservo[13] = 17;baize.Jointservo[14] = 18;
  baize.Jointservo[15] = 0;baize.Jointservo[16] = 1;baize.Jointservo[17] = 2;

  baize.direct[0] = 1;
  baize.direct[1] = -1;
  baize.direct[2] = 1;
  baize.direct[3] = 1;
  baize.direct[4] = -1;
  baize.direct[5] = 1;
  baize.direct[6] = 1;
  baize.direct[7] = -1;
  baize.direct[8] = 1;
  baize.direct[9] = 1;
  baize.direct[10] = -1;
  baize.direct[11] = 1;
  baize.direct[12] = 1;
  baize.direct[13] = -1;
  baize.direct[14] = 1;
  baize.direct[15] = 1;
  baize.direct[16] = -1;
  baize.direct[17] = 1;
  baize.init();
  baize.framewrite(baize.Servo0);
  delay(1000);
  Serial.println();
  Serial.println(millis());
  
//  kinRbLeg.forwardMDH();
//  Serial.println(millis());
//  kinRbLeg.PrintMatrixO();
//  kinRbLeg.PrintMatrixOb();
//
//  kinRbLeg.PrintEnd_effectorPoint();
//  Serial.println(millis());
//  printBaizeFootPoint();
//  Serial.println(millis());
//  CalEndpose_3();
//  Serial.println(millis());
  Serial.println(millis());
//  Baizeh1mini_forward_k();
  Serial.println(millis());

}

void loop() {
  // put your main code here, to run repeatedly:
  //正运动学
  kinRmLeg.forwardMDH();
  kinRfLeg.forwardMDH();
  kinLfLeg.forwardMDH();
  kinLmLeg.forwardMDH();
  kinLbLeg.forwardMDH();
  kinRbLeg.forwardMDH();
  //得到每条腿foot到base的齐次矩阵
  Matrix.Copy((mtx_type*)kinRmLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[0]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRfLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[1]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLfLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[2]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLmLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[3]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinLbLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[4]);//B=A;齐次矩阵赋值
  Matrix.Copy((mtx_type*)kinRbLeg.MatrixOb[4], N, N, (mtx_type*)Base_footM[5]);//B=A;齐次矩阵赋值
  
  for(int i=1;i<=20;i++)
  {
    float t = 2.0*PI*i/20.0;
    float x=stepx*(t-sin(t));
    float z=stepz*(1-cos(t));
    Serial.println("hello5");
    //右中腿
    Base_footM[0][0][3] = kinRmLeg.MatrixOb[4][0][3] + x;
    Base_footM[0][1][3] = kinRmLeg.MatrixOb[4][1][3];
    Base_footM[0][2][3] = kinRmLeg.MatrixOb[4][2][3] + z;

    Base_footM[1][0][3] = kinRfLeg.MatrixOb[4][0][3] + x;
    Base_footM[1][1][3] = kinRfLeg.MatrixOb[4][1][3];
    Base_footM[1][2][3] = kinRfLeg.MatrixOb[4][2][3] + z;

    Base_footM[2][0][3] = kinLfLeg.MatrixOb[4][0][3] + x;
    Base_footM[2][1][3] = kinLfLeg.MatrixOb[4][1][3];
    Base_footM[2][2][3] = kinLfLeg.MatrixOb[4][2][3] + z;

    Base_footM[3][0][3] = kinLmLeg.MatrixOb[4][0][3] + x;
    Base_footM[3][1][3] = kinLmLeg.MatrixOb[4][1][3];
    Base_footM[3][2][3] = kinLmLeg.MatrixOb[4][2][3] + z;

    Base_footM[4][0][3] = kinLbLeg.MatrixOb[4][0][3] + x;
    Base_footM[4][1][3] = kinLbLeg.MatrixOb[4][1][3];
    Base_footM[4][2][3] = kinLbLeg.MatrixOb[4][2][3] + z;
  
    Base_footM[5][0][3] = kinRbLeg.MatrixOb[4][0][3] + x;
    Base_footM[5][1][3] = kinRbLeg.MatrixOb[4][1][3];
    Base_footM[5][2][3] = kinRbLeg.MatrixOb[4][2][3] + z;
    Serial.println("hello6");
//    printBaseFootpose();
    //首先找到leg根部到baselink矩阵，赋值给Base_legM
    Matrix.Copy((mtx_type*)kinRmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[0]);//B=A;齐次矩阵赋值
    Matrix.Copy((mtx_type*)kinRfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[1]);//B=A;齐次矩阵赋值
    Matrix.Copy((mtx_type*)kinLfLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[2]);//B=A;齐次矩阵赋值
    Matrix.Copy((mtx_type*)kinLmLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[3]);//B=A;齐次矩阵赋值
    Matrix.Copy((mtx_type*)kinLbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[4]);//B=A;齐次矩阵赋值
    Matrix.Copy((mtx_type*)kinRbLeg.MatrixOb[1], N, N, (mtx_type*)Base_legM[5]);//B=A;齐次矩阵赋值
    
    //然后求leg根部到baselink逆矩阵
    Matrix.Invert((mtx_type*)Base_legM[0], N);
    Matrix.Invert((mtx_type*)Base_legM[1], N);
    Matrix.Invert((mtx_type*)Base_legM[2], N);
    Matrix.Invert((mtx_type*)Base_legM[3], N);
    Matrix.Invert((mtx_type*)Base_legM[4], N);
    Matrix.Invert((mtx_type*)Base_legM[5], N);
  
    //然后逆矩阵右边乘以MatrixOb,得到的就是foot到leg根部的矩阵
    //C=A*B;
    //Multiply(mtx_type* A, mtx_type* B, int m, int p, int n, mtx_type* C)
    //Leg_footM = Base_legM-1 *(Base_legM * Leg_FootM) = Base_legM-1 * Base_FootM
    Matrix.Multiply((mtx_type*)Base_legM[0], (mtx_type*)Base_footM[0], N, N, N, (mtx_type*)Leg_footM[0]);
    Matrix.Multiply((mtx_type*)Base_legM[1], (mtx_type*)Base_footM[1], N, N, N, (mtx_type*)Leg_footM[1]);
    Matrix.Multiply((mtx_type*)Base_legM[2], (mtx_type*)Base_footM[2], N, N, N, (mtx_type*)Leg_footM[2]);
    Matrix.Multiply((mtx_type*)Base_legM[3], (mtx_type*)Base_footM[3], N, N, N, (mtx_type*)Leg_footM[3]);
    Matrix.Multiply((mtx_type*)Base_legM[4], (mtx_type*)Base_footM[4], N, N, N, (mtx_type*)Leg_footM[4]);
    Matrix.Multiply((mtx_type*)Base_legM[5], (mtx_type*)Base_footM[5], N, N, N, (mtx_type*)Leg_footM[5]);
  
    //foot到leg根部的齐次矩阵里面最后一列就是坐标了
    for(int i=0;i<6;i++)
    {
      Endpose_3[i][0][0] = Leg_footM[i][0][3];//x
      Endpose_3[i][1][0] = Leg_footM[i][1][3];//y
      Endpose_3[i][2][0] = Leg_footM[i][2][3];//z
      Endpose_3[i][3][0] = 1.0;
    }
//    printLegFootpose();
    //根据坐标逆解关节变量，OK了。
    //右中腿
    float zuobiao1[3];
    zuobiao1[0] = Endpose_3[0][0][0];
    zuobiao1[1] = Endpose_3[0][1][0];
    zuobiao1[2] = Endpose_3[0][2][0];
    ik4(zuobiao1);
    baize.Servo_r[0] = theta_r[0]*180.0/PI;
    baize.Servo_r[1] = theta_r[1]*180.0/PI;
    baize.Servo_r[2] = theta_r[2]*180.0/PI;
    //右前腿
    zuobiao1[0] = Endpose_3[1][0][0];
    zuobiao1[1] = Endpose_3[1][1][0];
    zuobiao1[2] = Endpose_3[1][2][0];
    ik4(zuobiao1);
    baize.Servo_r[3] = theta_r[0]*180.0/PI;
    baize.Servo_r[4] = theta_r[1]*180.0/PI;
    baize.Servo_r[5] = theta_r[2]*180.0/PI;
  
    //左前腿
    zuobiao1[0] = Endpose_3[2][0][0];
    zuobiao1[1] = Endpose_3[2][1][0];
    zuobiao1[2] = Endpose_3[2][2][0];
    ik4(zuobiao1);
    baize.Servo_r[6] = theta_r[0]*180.0/PI;
    baize.Servo_r[7] = theta_r[1]*180.0/PI;
    baize.Servo_r[8] = theta_r[2]*180.0/PI;
  
    //左中腿
    zuobiao1[0] = Endpose_3[3][0][0];
    zuobiao1[1] = Endpose_3[3][1][0];
    zuobiao1[2] = Endpose_3[3][2][0];
    ik4(zuobiao1);
    baize.Servo_r[9] = theta_r[0]*180.0/PI;
    baize.Servo_r[10] = theta_r[1]*180.0/PI;
    baize.Servo_r[11] = theta_r[2]*180.0/PI;
  
    //左后腿
    zuobiao1[0] = Endpose_3[4][0][0];
    zuobiao1[1] = Endpose_3[4][1][0];
    zuobiao1[2] = Endpose_3[4][2][0];
    ik4(zuobiao1);
    baize.Servo_r[12] = theta_r[0]*180.0/PI;
    baize.Servo_r[13] = theta_r[1]*180.0/PI;
    baize.Servo_r[14] = theta_r[2]*180.0/PI;
  
    //左后腿
    zuobiao1[0] = Endpose_3[5][0][0];
    zuobiao1[1] = Endpose_3[5][1][0];
    zuobiao1[2] = Endpose_3[5][2][0];
    ik4(zuobiao1);
    baize.Servo_r[15] = theta_r[0]*180.0/PI;
    baize.Servo_r[16] = theta_r[1]*180.0/PI;
    baize.Servo_r[17] = theta_r[2]*180.0/PI;
    for(int i=0;i<18;i++)
    {
      Serial.print("S");
      Serial.print(i);
      Serial.print(" :");
      Serial.print(baize.Servo_r[i]);
      Serial.print(" ");
    }
    baize.framewrite(baize.Servo_r);
    delay(20);
  }
  
  delay(2000);
  
  
}
