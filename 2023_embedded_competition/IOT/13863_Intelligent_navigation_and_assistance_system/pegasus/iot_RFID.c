#include<stdio.h>
#include<string.h>
#include<stdbool.h>
#include<math.h>
typedef struct Node{
    int first;//书号
    bool second;//false没借true借走
} pair;

//可能需要向云端返回消息，借书功能不对小车进行控制，随着Uart主程序一起运行即可


char BookNo_RFID[40]={0};
int BookNo_int=0;
pair Book[10];
void set_BookNo(char *arr)//RFID获取到书号先执行这个函数
{
    
    // Book[0].second=false;//Book[0].second若是true则代表借走了  在别的文件中判断这个就能知道借走没有
    strcpy(BookNo_RFID,arr);
    Char_int_BookNo();
    Book[0].first=BookNo_int;
    // Borrowed(BookNo_int);
    return;
}
int Borrowed(int BookNo)
{
    printf("Borrowin:%d\n",Book[0].second);
    if(BookNo==Book[0].first)//置换借书状态
    {
        if(Book[0].second==true)
        {
            Book[0].second=false;
            printf("Borrow1:%d\n",Book[0].second);
            return 0;
        }
        else {
            Book[0].second=true;
            printf("Borrow2:%d\n",Book[0].second);
            return 1;
        }
    }
    return -1;
}

int Get_BookNo()
{
    return BookNo_int;
}

int Char_int(unsigned char *arr,int len)
{
    int ans=0;
    int times=len-1;
    for(int i=0;i<len;i++)
    {
        ans+=(int)((arr[i]-'0')*pow(10,times--));
    }
    return ans;
}
void Char_int_BookNo()
{
    int count=0;
    unsigned char temp[11]={0};
    //找到书号
    for(int i=0;i<strlen(BookNo_RFID);i++)
    {
        if(BookNo_RFID[i]>='0'&&BookNo_RFID[i]<='9')
        {
            temp[count++]=BookNo_RFID[i];
        }
    }
    // printf("%s\n",temp);
    BookNo_int=Char_int(temp,count);
    return;
}