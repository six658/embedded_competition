import random
import time
from concurrent.futures import ThreadPoolExecutor
from flask import Flask, request
import requests
import threading

node_total_number=3
port_car_01=5001
port_car_02=5002
port_car_03=5003

my_node_identifier=3

my_state=0
my_term=1
my_leader=-1
leader_term=-1


HeartBeat_received=False
campaign_msg_list=[] #收到的竞选节点列表，存的是参加竞选的节点的编号，用列表存储是因为需要关注节点的顺序
ballot_set=set() #follower给自己的投票，存的是投票节点的编号

class str_parse:
    def type(self,msg):
        if(msg[0:9]=='HeartBeat'):
            return 'HeartBeat'
        elif(msg[0:14]=='give me a vote'):
            return 'give me a vote'
        elif(msg[0:15]=='give you a vote'):
            return 'give you a vote'
        else:
            return 'not a standard message'
    def identifier(self,msg):
        t=msg[-6:-4]
        return int(t)
    def term(self,msg):
        t=msg[-3:]
        return int(t)
    def get_id_and_term(self,id, term):
        if (id < 10):
            str_node_identifier = "0" + str(id)
        else:
            str_node_identifier = str(id)
        if (term < 10):
            str_term = '00' + str(term)
        elif (term < 100):
            str_term = '0' + str(term)
        else:
            str_term = str(term)
        return str_node_identifier+"."+str_term


app = Flask(__name__)

def receive_msg():
    strp=str_parse()
    while True:
        # 这里可以编写接收字符串的逻辑
        # 例如，可以使用 Flask 的路由和装饰器来定义字符串的处理函数
        @app.route('/receive', methods=['POST'])
        def handle_string():
            global leader_term
            global my_leader
            global my_state
            global my_term
            global HeartBeat_received
            global ballot_set

            received_string = request.form.get('string')
            # 处理接收到的字符串
            print("Received string:", received_string)
            if(strp.type(received_string)=='HeartBeat'):
                HeartBeat_received = True
                HearBeat_term=strp.term(received_string)
                #旧leader看到新leader自动退位
                if(my_state==2 and my_term<HearBeat_term):
                    my_leader=strp.identifier(received_string)
                    leader_term=HearBeat_term
                    my_state=0
                #一旦有人成功竞选其他人立刻放弃竞选
                elif(my_state==1):
                    my_leader = strp.identifier(received_string)
                    leader_term = HearBeat_term
                    my_state = 0
            elif(strp.type(received_string)=='give me a vote'):
                campaign_msg_list.append([strp.identifier(received_string),strp.term(received_string)])
            elif(strp.type(received_string)=='give you a vote'):
                ballot_set.add(strp.identifier(received_string))
            return "String received successfully."

        # 运行 Flask 服务器
        app.run(host='localhost', port=5000+my_node_identifier)

def send_msg(msg,port):
    url = "http://localhost:"+str(port)+"/receive"
    payload = {'string': msg}
    response = requests.post(url, data=payload)
    if response.status_code == 200:
        print("String sent successfully.")
    else:
        print("Failed to send string.")


# follower重置timeout返回1，不重置返回0，candidate遇到更新的任期返回2
def vote_for_candidate() -> int:
    global my_state
    global my_term
    strp = str_parse()

    if (my_state < 2 and len(campaign_msg_list)):
        while (len(campaign_msg_list)):
            item = campaign_msg_list[0]
            campaign_msg_list.pop(0)
            campaign_id = item[0]
            campaign_term = item[1]
            # candidate的term+1在实现上是先发消息，后+1，因此下面的判断是二者任期相等
            # follower收到第一个任期与自己相等的candidate的消息就会term+1
            # 通过任期判断保证follower只给其中一个candidate投票
            if(my_state==0):
                #一定是投票才会更新自己的任期（通常是+1），而每个节点在一个任期内不会重复投票
                #节点在同一个任期内不重复投票通过判断任期来限制
                if (campaign_term>=my_term+1):
                    my_term = campaign_term
                    dst_port = 5000 + campaign_id
                    str_info = strp.get_id_and_term(my_node_identifier, my_term)
                    sending_msg = "give you a vote, I am " + str_info
                    send_msg(sending_msg, dst_port)
                    return 1
            #candidate给自己投票，但仍然需要处理遇到更高任期的candidate的情况
            elif(my_state==1):
                if(campaign_term>=my_term+1):
                    my_state=0
                    my_term=campaign_term
                    return 2
        # 这样实现也不是不行，就是return太慢了，可能会导致candidate有点多，震荡更久
    return 0




#检查来自leader的心跳,candidate的竞选投票也被视作心跳
#设定一个存储空间，来存心跳，如果存储空间中有心跳则清空心跳并返回True，否则返回False
#同时还要处理投票消息并投票
def check_HeartBeat() -> bool:
    #print('T1')
    global my_term
    global HeartBeat_received
    if(HeartBeat_received==True):
        HeartBeat_received=False
        return True
    if(vote_for_candidate()==1):
        return True
    return False


class raft:
    def follower(self):
        global my_state
        global my_term


        timeout_ms = random.randint(4000, 8000)


        T1 = time.time() #计时开始

        while(True):
            #只有收到心跳就会重置timeout，无论心跳来自leader还是来自candidate
            if(check_HeartBeat()):
                T1 = time.time() #重新开始计时
            else:
                T2 = time.time()
                run_time_ms=(T2-T1)*1000
                if(run_time_ms>timeout_ms):
                    my_state=1
                    return

    def candidate(self):
        global my_state
        global my_term
        global my_leader
        global leader_term
        global HeartBeat_received
        global ballot_set


        my_term=my_term+1

        strp = str_parse()
        ballot_set = set()
        timeout_ms = random.randint(1500, 3000)
        T1 = time.time()  # 计时开始

        while(True):
            #接收消息的线程看到有新leader出现就会改动my_state
            if(my_state==0):
                return
            # 尽量让candidate给第一个收到竞选消息的节点投票而不是强制给自己投票，这样可以加快共识速度
            # 我看大佬的实现是给自己投票，那我也给自己投票吧，因为candidate给其他candidate投票会涉及任期问题，给自己投票可以避免问题复杂化
            for i in range(1, node_total_number + 1):
                if(i==my_node_identifier):
                    continue
                str_info = strp.get_id_and_term(my_node_identifier, my_term)
                sending_msg = 'give me a vote, I am ' + str_info
                send_msg(sending_msg, 5000 + i)
            # 遇到更新任期的节点自动变回follower
            if(vote_for_candidate()==2):
                if(my_state==0):
                    return
            # 等待一段时间来接收来自节点的投票，并把收到的选票信息放进ballot_set
            # code
            #print("T3")
            if(HeartBeat_received==True):
                my_state=0
                HeartBeat_received=False
                return
            #print("T4")
            if( len(ballot_set)+1 > node_total_number / 2 ):
                my_state=2
                my_leader=my_node_identifier
                leader_term=my_term
                return
            #print("T5")
            T2 = time.time()
            run_time_ms = (T2 - T1) * 1000
            #print("T6")
            if (run_time_ms > timeout_ms):
                my_state = 0
                return


    # 发送心跳给其他所有节点，包括所有candidate和所有follower，无视来自candidate的选票消息，用心跳回复它即可
    def leader(self):
        global my_state
        global my_leader
        sending_period=200
        while(True):
            # 接收消息的线程看到有新leader出现，就会改动my_term
            if (my_state==0):
                return
            for i in range(1,node_total_number+1):
                if i==my_node_identifier:
                    continue
                strp=str_parse()
                str_info=strp.get_id_and_term(my_node_identifier,my_term)
                sending_msg="HeartBeat, I am "+str_info
                send_msg(sending_msg,5000+i)
            threading.Event().wait(sending_period/1000)


def run_raft():
    raft_instance=raft()
    while(True):
        print("my_state:" + str(my_state))
        if(my_state==0):
            raft_instance.follower()
        elif(my_state==1):
            raft_instance.candidate()
        elif(my_state==2):
            raft_instance.leader()
        else:
            print("state error")
            break


if __name__=='__main__':
    # 创建线程池
    with ThreadPoolExecutor(max_workers=2) as executor:
        # 提交接收字符串的任务给线程池
        executor.submit(receive_msg)
        # 提交发送字符串的任务给线程池
        executor.submit(run_raft)
