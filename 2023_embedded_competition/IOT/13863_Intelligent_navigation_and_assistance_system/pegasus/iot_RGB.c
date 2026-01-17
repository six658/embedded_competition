#include<stdio.h>
#include<string.h>
#include<stdbool.h>
#include<math.h>

void Get_RGB(char *arr);
int R_int;
int G_int;
int B_int;

int Get_RGB_R()
{
    return R_int;
}
int Get_RGB_G()
{
    return G_int;
}
int Get_RGB_B()
{
    return B_int;
}


int char_int_RGB(char *arr,int len)
{
    for(int i=len-1;i>=0;i--)
    {
        if(arr[i]!=' ')break;
        len--;
    }
    int ans=0;
    int times=len-1;
    for(int i=0;i<len;i++)
    {
        ans+=(int)((arr[i]-'0')*pow(10,times--));
    }
    return ans;
}
char R[3],G[3],B[3];
void Get_RGB(char *arr)
{
    if(strstr(arr,"ERROR_1"))return;
    // printf("Origin ARR:%s\n",arr);
    int countR=0;
    int countG=0;
    int countB=0;
    
    int len=strlen(arr);

    memset(R,0,sizeof(char)*3); 
    memset(G,0,sizeof(char)*3); 
    memset(B,0,sizeof(char)*3); 
    //R
    for(int i=0;i<len;i++)
    {
        if(arr[i]=='R'&&arr[i-1]!='O')
        {
            for(int j=i+2;arr[j]!='G'&&countR<=3;j++)
            {
                R[countR++]=arr[j];
            }
            break;
        }
    }
    //G
    for(int i=0;i<len;i++)
    {
        if(arr[i]=='G')
        {
            for(int j=i+2;arr[j]!='B'&&countG<=3;j++)
            {
                G[countG++]=arr[j];
            }
            break;
        }
    }
    //B
    for(int i=0;i<len;i++)
    {
        if(arr[i]=='B')
        {
            for(int j=i+2;arr[j]!='\r'&&countB<=3;j++)
            {
                B[countB++]=arr[j];
            }
            break;
        }
    }
    int R1=char_int_RGB(R,countR);
    int G1=char_int_RGB(G,countG);
    int B1=char_int_RGB(B,countB);
    if((R1>=0&&R1<=255)&&(G1>=0&&G1<=255)&&(B1>=0&&B1<=255))
    {
        printf("\nR:%d G:%d B:%d",R1,G1,B1);
        R_int=R1;
        G_int=G1;
        B_int=B1;
    }
    putchar('\n');
    return;
}