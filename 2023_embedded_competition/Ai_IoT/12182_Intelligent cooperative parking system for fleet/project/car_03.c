#include<stdio.h>
#include<stdlib.h>
#include<time.h>
#include<string.h>

#ifndef NET_PARAMS_H
#define NET_PARAMS_H

#ifndef PARAM_HOTSPOT_SSID
#define PARAM_HOTSPOT_SSID "hispark"   // your AP SSID
#endif

#ifndef PARAM_HOTSPOT_PSK
#define PARAM_HOTSPOT_PSK  "12345678"  // your AP PSK
#endif

#ifndef PARAM_HOTSPOT_TYPE
#define PARAM_HOTSPOT_TYPE WIFI_SEC_TYPE_PSK // defined in wifi_device_config.h
#endif

#ifndef PARAM_SERVER_ADDR1
#define PARAM_SERVER_ADDR1 "192.168.137.137" // server_1 IP address
#endif

#ifndef PARAM_SERVER_PORT1
#define PARAM_SERVER_PORT1 5001             // server_1 port
#endif

#ifndef PARAM_SERVER_ADDR2
#define PARAM_SERVER_ADDR2 "192.168.137.137" // server_2 IP address
#endif

#ifndef PARAM_SERVER_PORT2
#define PARAM_SERVER_PORT2 5002              // server_2 port
#endif

#ifndef PARAM_SERVER_ADDR3
#define PARAM_SERVER_ADDR3 "192.168.137.137" // server_2 IP address
#endif

#ifndef PARAM_SERVER_PORT3
#define PARAM_SERVER_PORT3 5003            // server_2 port
#endif

#endif  // NET_PARAMS_H


char* IP_address(int x)
{
	if(x==1)
		return PARAM_SERVER_ADDR1;
	else if(x==2)
		return PARAM_SERVER_ADDR2;
	else if(x==3)
		return PARAM_SERVER_ADDR3;
}
unsigned short PORT(int x)
{
	if(x==1)
		return PARAM_SERVER_PORT1;
	else if(x==2)
		return PARAM_SERVER_PORT2;
	else if(x==3)
		return PARAM_SERVER_PORT3;
}



const int node_total_number=3;//将其设为常量，以至于可以给结构体初始化

int port_car_01=5001;
int port_car_02=5002;
int port_car_03=5003;

int my_node_identifier=3;

int my_state=0;
int my_term=1;
int my_leader=-1;
int leader_term=-1;

int HeartBeat_received=0;



char* str_type(char* input_string)
{
	char *t1="HeartBeat";
	char *t2="give me a vote";
	char *t3="give you a vote";
	char *t4="not a standard message";
	if(strncmp(input_string,t1,9)==0)
		return t1;
	else if(strncmp(input_string,t2,14)==0)
		return t2;
	else if(strncmp(input_string,t3,15)==0)
		return t3;
	return t4;
}
int str_identifier(char* input_string)
{
	int len=strlen(input_string);
	int v1,v2;
	v1=input_string[len-6]-'0';
	v2=input_string[len-5]-'0';
	return v1*10+v2;
}
int str_term(char* input_string)
{
	int len=strlen(input_string);
	int v1,v2,v3;
	v1=input_string[len-3]-'0';
	v2=input_string[len-2]-'0';
	v3=input_string[len-1]-'0';
	return v1*100+v2*10+v3;
}
char* charToString(char ch)
{
	//这里必须设置为静态变量，否则局部变量会被销毁
	static char temp_str[2];
    temp_str[0] = ch;
    temp_str[1] = '\0';
    return temp_str;
}
char* get_id_and_term(int id,int term)
{
	//这里必须设置为静态变量，否则局部变量会被销毁
	static char res[50]="";
	res[0]='\0';//清空字符串
	if(id<10)
	{
		strcat(res,"0");
		strcat(res,charToString('0'+id));
	}
	else
	{
		strcat(res,charToString('0'+id/10));
		strcat(res,charToString('0'+id%10));
	}
	strcat(res,".");
	if(term<10)
	{
		strcat(res,"00");
		strcat(res,charToString('0'+term));
	}
	else if(term<100)
	{
		strcat(res,"0");
		strcat(res,charToString('0'+term/10));
		strcat(res,charToString('0'+term%10));
	}
	else
	{
		strcat(res,charToString('0'+term/100));
		strcat(res,charToString('0'+term%100/10));
		strcat(res,charToString('0'+term%10));
	}
	return res;
}

struct Campaign_Msg_List
{
	//舍弃第[0]个空间，从第[1]个空间开始存数据
	int L,R;
	int id[500],term[500];
}list={1,0};

struct Ballot_Set
{
	int len;
	int ballot_status[110];
	
}set={node_total_number};

void list_append(char *str)
{
	list.R++;
	list.id[list.R]=str_identifier(str);
	list.term[list.R]=str_term(str);
}
void list_pop_front()
{
	list.L++;
}
int list_get_id()
{
	return list.id[list.L];
}
int list_get_term()
{
	return list.term[list.L];
}
int list_size()
{
	return list.R-list.L+1;
}

void set_clear()
{
	for(int i=0;i<=105;i++)
		set.ballot_status[i]=0;
}
int set_count()
{
	int cnt=0;
	for(int i=0;i<=105;i++)
		if(set.ballot_status[i]==1)
			cnt++;
	return cnt;
}
void set_add(int x)
{
	set.ballot_status[x]=1;
}
void set_remove(int x)
{
	set.ballot_status[x]=0;
}

int rand_int(int L,int R)
{
	int x=rand()%(R-L+1);
	x=x+L;
	return x;
}


//void receive_msg(int local_ip,int local_port)
void receive_msg(int local_id)
{
	char *local_ip=IP_address(local_id);
	int local_port=PORT(local_id);
	Test_TCP_MessageReceive(local_ip,local_port);
	//将buffer中的值赋值给receive_string
	char *receive_string;//将消息收到的字符串存到这个指针指向的位置
	printf("Received string:%s\n", received_string);
	if( strncmp(str_type(received_string),"HeartBeat") )
	{
		HeartBeat_received=1;
		int HeartBeat_term=str_term(received_string);
		//旧leader看到新leader自动退位
		if(my_state==2 && my_term<HeartBeat_term)
		{
			my_leader=str_identifier(received_string);
			leader_term=HeartBeat_term;
			my_state=0;
		}
		else if(my_state==1)
		{
			my_leader=str_identifier(received_string);
			leader_term = HearBeat_term;
            my_state = 0;
		}
	}
	else if( strncmp(str_type(received_string),"give me a vote") )
		list_append(received_string);
	else if( strncmp(str_type(received_string),"give you a vote") )
		set_add(str_identifier(received_string));
}

//void send_msg(char *msg,int dst_ip,int dst_port)
void send_msg(char* msg,int dst_id)
{
	char *dst_ip=IP_address(dst_id);
	int dst_port=PORT(dst_id);
	Task_TCp_MessageSend(msg,dst_ip,dst_port);
}

//follower重置timeout返回1，不重置返回0，candidate遇到更新的任期返回2
int vote_for_candidate()
{
	if(my_state<2 && list_size()>0)
	{
		while(list_size())
		{
			int campaign_id=list_get_id();
			int campaign_term=list_get_term();
			list_pop_front();
			if(my_state==0)
			{
				if(campaign_term>=my_term+1)
				{
					my_term=campaign_term
					dst_id=campaign_idl
					char* str_info=get_id_and_term(my_node_identifier,my_term);
					char* sending_msg="give you a vote, I am ";
					strcat(sending_msg,str_info);
					send_msg(sending_msg,i);
					return 1;
				}
			}
			else if(my_state==1)
			{
				if(campaign_term>=my_term+1)
					my_state=0;
					my_term=campaign_term;
					return 2;
			}
		}
	}
	return 0;
}


int check_HeartBeat()
{
	if(HeartBeat_received==1)
	{
		HeartBeat_received=0;
		return 1;
	}
	if(vote_for_candidate()==1)
		return 1;
	return 0;
}


void run_follower()
{
	int T1,T2,timeout_ms,run_time_ms;
	timeout_ms=rand_int(4000,8000);
	T1=clock();
	while(1)
	{
		if(check_HeartBeat())
			T1=clock();
		else
		{
			T2=clock();
			run_time_ms=T2-T1;
			if(run_time_ms<timeout_ms)
			{
				my_state=1;
				return;
			}
		}
	}
}

void run_candidate()
{
	my_term++;
	set_clear();
	int T1,T2,timeout_ms,run_time_ms;
	timeout_ms=rand_int(1500,3000);
	T1=clock();
	while(1)
	{
		if(my_state==0)
			return;
		for(int i=1;i<=node_total_number)
		{
			if(i==my_node_identifier)
				continue;
			char *str_info=get_id_and_term(my_node_identifier,my_term);
			char *sending_msg="give me a vote, I am ";
			strcar(sending_msg,str_info);
			send_msg(sending_msg,i);
		}
		if(vote_for_candidate()==2)
			if(my_state==0)
				return;
		if(HeartBeat_received==1)
		{
			my_state=0;
			HeartBeat_received=0;
			return;
		}
		if(set_count()+1>node_total_number/2)
		{
			my_state=2;
			my_leader=my_node_identifier;
			leader_term=my_term;
			return;
		}
		T2=clock();
		run_time_ms=T2-T1;
		if(run_time_ms>timeout_ms)
		{
			my_state=0;
			return;
		}
	}
}

void run_leader()
{
	while(1)
	{
		if(my_state==0)
			return;
		for(int i=1;i<=node_total_number)
		{
			if(i==my_node_identifier)
				continue;
			char* str_info=get_id_and_term(my_node_identifier,my_term);
			char* sending_msg="HeartBeat, I am ";
			strcat(sending_msg,str_info);
			send_msg(sending_msg,i);
		}
		osDelay(200);//我也不知道单位是ms还是s，先认为是ms，以及要注意引入头文件
	}
}




void raft_kernel()
{
	while(1)
	{
		print("my_state:%s",charToString('0'+my_state));
		if(my_state==0)
			run_follower();
		else if(my_state==1)
			run_candidate();
		else if(my_state==2)
			run_leader();
	}
}






void Thread_Management(void)
{
    osThreadAttr_t attr1;

    attr1.name = "BasicControl";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 10240;
    attr1.priority = 25;

    if (osThreadNew(Task_BasicControl, NULL, &attr1) == NULL) printf("Error:failed to create BasicControl!\n");


    osThreadAttr_t attr2;

    attr2.name = "NetDemoTask";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = 10240; /* 堆栈大小为10240 */
    attr2.priority = 24;

    if (osThreadNew(Task_NetConnection, NULL, &attr2) == NULL) printf("Error: failed to create NetConnection\n");
}
APP_FEATURE_INIT(Thread_Management);