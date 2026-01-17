#include <stdio.h>
#include<stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "ohos_init.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

//turn逻辑和点的更新逻辑

#define Red_limit 130

int map[6][4]={
{0,0,0,0},
{0,1,0,0},
{0,1,0,0},
{0,1,1,1},
{0,1,0,1},
{0,1,1,1},
};  //存障碍（0），路径结构（1），最优路径（2）
int mark[6][4]={
{0,0,0,0},
{0,1,0,0},
{0,1,0,0},
{0,1,1,1},
{0,1,0,1},
{0,1,1,1},
};  
int m=5,n=3;//地图右下角
//dir判断小车目前上下左右运动的方向
int dir=1; //   1/-1 row 正/反      column 2/-2 正反   
int row=1;//记录小车现在的位置（根据读取到的红色块行或者列加减1）Car_row
int column=1; 
int color_flag=1;
int bfs_flag=1;
int endx=0;
int endy=0;
typedef struct LNode{
	
	int x;
	int y;
	struct LNode *next;
	struct LNode *front;
	
}LNode,*LinkList;

//功能：根据输入的起点和终点求出最短路径并将路径对应的点赋值为2
int  bfs (int n,int m,int x0,int y0,int xend,int yend)  //x0,y0初始点      xend,yend终点
{
  	LinkList fat,son,newnode,p,q;
	int find=0;
	
	//空头结点 ,初始化 
	fat=(LinkList)malloc(sizeof(LNode));
	fat->next=NULL;
	fat->front=NULL;
	son=(LinkList)malloc(sizeof(LNode));
	son->next=NULL;
	son->front=NULL;
	
	//初始结点 
	newnode=(LinkList)malloc(sizeof(LNode));
	newnode->x=x0;
	newnode->y=y0;
	newnode->next=NULL;
	newnode->front=NULL;
	fat->next=newnode;
	son=fat;
	p=fat->next;
	 
	while(p!=q&&find!=1){
		
		//定位
		q=p;
		
		
		
		while(son!=q){
			
			//向上拓展 
			if(mark[(son->next)->x-1][(son->next)->y]==1&&(son->next)->x-1<=n&&(son->next)->x-1>=1&&(son->next)->y<=m&&(son->next)->y>=1&&find==0){
				
				mark[(son->next)->x-1][(son->next)->y]=1;
				
				newnode=(LinkList)malloc(sizeof(LNode));
				newnode->next=NULL;
				newnode->x=(son->next)->x-1;
   	newnode->y=(son->next)->y;
   	newnode->front=son->next;
   	
   	if(newnode->x==xend&&newnode->y==yend){
   		find=1;
   		
   	}
   	 
   	
   	p->next=newnode;
   	p=p->next;
   	
			}
			//向右
			if(mark[(son->next)->x][(son->next)->y+1]==1&&(son->next)->x<=n&&(son->next)->x>=1&&(son->next)->y+1<=m&&(son->next)->y+1>=1&&find==0){
				
				mark[(son->next)->x][(son->next)->y+1]=1;
				
				newnode=(LinkList)malloc(sizeof(LNode));
				newnode->next=NULL;
				newnode->x=(son->next)->x;
   	newnode->y=(son->next)->y+1;
   	newnode->front=son->next;
   	
   	if(newnode->x==xend&&newnode->y==yend){
   		find=1;
   		
   	}
   	
   	p->next=newnode;
   	p=p->next;
				
			}
			//向下
			if(mark[(son->next)->x+1][(son->next)->y]==1&&(son->next)->x+1<=n&&(son->next)->x+1>=1&&(son->next)->y<=m&&(son->next)->y>=1&&find==0){
				
				mark[(son->next)->x+1][(son->next)->y]=1;
				
				newnode=(LinkList)malloc(sizeof(LNode));
				newnode->next=NULL;
				newnode->x=(son->next)->x+1;
   	newnode->y=(son->next)->y;
   	newnode->front=son->next;
   	
   	if(newnode->x==xend&&newnode->y==yend){
   		find=1;
   		
   	}
   	
   	p->next=newnode;
   	p=p->next;
				
			}
			//向左 
			if(mark[(son->next)->x][(son->next)->y-1]==1&&(son->next)->x<=n&&(son->next)->x>=1&&(son->next)->y-1<=m&&(son->next)->y-1>=1&&find==0){
				
				mark[(son->next)->x][(son->next)->y-1]=1;
				
				newnode=(LinkList)malloc(sizeof(LNode));
				newnode->next=NULL;
				newnode->x=(son->next)->x;
   	newnode->y=(son->next)->y-1;
   	newnode->front=son->next;
   	
   	if(newnode->x==xend&&newnode->y==yend){
   		find=1;
   		
   	}
   	
   	p->next=newnode;
   	p=p->next;
				
			}
			
			
			son=son->next;
			
		}
	}
	//此时p为最后一个结点 
	if(find==1){
		
		while(p->front!=NULL){
			map[p->x][p->y]=2;
			p=p->front;
		}
	}
	return find;
}

//小车方向判断
void dir_judge()
{
  if (map[row][column]==2&&map[row+1][column]==2)
  dir=1;
  if (map[row][column]==2&&map[row-1][column]==2)
  dir=-1;
  if (map[row][column]==2&&map[row][column+1]==2)
  dir=2;
  if (map[row][column]==2&&map[row][column-1]==2)
  dir=-2;
}

//car位置更新函数
void update()
{
    if (dir==1)
    {
        row++;
    }
    if (dir==-1)
    {
        row--;
    }
    if (dir==2)
    {
        column++;
    }
    if (dir==-2)
    {
        column--;
    }
}

//小车转向执行判断函数
void turn_judge()
{
    if ((dir==1&&map[row+1][column]==2)||(dir==2&&map[row][column+1]==2)||(dir==-1&&map[row-1][column]==2)||(dir==-2&&map[row][column-1]==2))
  {
    car_forward0();
	osDelay(20);
    car_stop0();
  }
  if ((dir==1&&map[row][column+1]==2)||(dir==2&&map[row-1][column]==2)||(dir==-1&&map[row][column-1]==2)||(dir==-2&&map[row
  +1][column]==2))
  {
    car_left();
    osDelay(60);
	car_forward0();
	osDelay(10);
    car_stop0();
  }
  if ((dir==1&&map[row][column-1]==2)||(dir==2&&map[row+1][column]==2)||(dir==-1&&map[row][column+1]==2)||(dir==-2&&map[row-1][column]==2))
  {
	car_right();
	osDelay(50);
	car_forward0();
	osDelay(10);
	car_stop0();
  }

}

//路径生成代码

void way_generation(int startx,int starty,int endx,int endy)
{
    // printf ("reach red");
    row=startx;
    column=starty;
    map[startx][starty]=2;
    bfs(m,n,startx,starty,endx,endy);  //反复调用shortest_pass函数的情况下只执行一次bfs代码，生成地图
    bfs_flag=0;
    for (int i=1;i<=m;i++){
        for (int j=1;j<=n;j++)
        {
            printf (" %d ",map[i][j]);
        }
        printf ("\n");
    }

}

void shortest_pass(int R,int G,int B)
{
	
	//生成地图
	// int R=Get_RGB_R();
	// int G=Get_RGB_G();
	// int B=Get_RGB_B();
	printf("\nR:%d G:%d B:%d",R,G,B);
	printf("\nRow:%dColumn:%d\n",row,column);
	printf("dir is %d",dir);
	printf("Row_Navi: %d Column:%d bfs_flag=%d\n",endx,endy,bfs_flag);
	if(endx||(iot_Get_Row()&&iot_Get_Column()))
	{

	

      //1小车下面路面的颜色是黑色，0 代表现在小车所处的位置下面是红色
	if (bfs_flag==1)
	{
	
        way_generation(1,1,iot_Get_Row(),iot_Get_Column()),
        endx=iot_Get_Row();
		// iot_init_Row();
        endy=iot_Get_Column();
		// iot_init_Column();
		car_forward0();
	}

	// while()
    if ((row!=endx||column!=endy))
    {
        printf ("leave red");
        //小车导航

        //judge判断得到红点前的dir1
        dir_judge();
        //map（row，column）置1；
        map[row][column]=1;

	    
		//读到红带
        if (color_flag==1&&R>50&&R>G&&R>B)
        {
            //根据dir1判断当前所在位置并更新
            update();
            //给出指令判断转向或执行
            turn_judge();
			color_flag=0;
        }
		

		if (color_flag==0&&R<50&&G<50&&B<50)   //现在状态一直是红色，然后识别到黑色(代表经过红色点)
		{
			color_flag=1;   //调整标签
			dir_judge();    //再次判断方向
			car_forward0();
		}
		

       
    }
	else
	{
		car_stop0();
	}
	}
}
