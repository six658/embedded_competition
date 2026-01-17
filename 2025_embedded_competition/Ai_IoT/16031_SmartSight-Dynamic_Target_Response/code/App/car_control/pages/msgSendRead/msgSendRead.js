// const app = getApp()

var udp  =  wx.createUDPSocket();
var port = udp.bind(6655);//绑定本机端口号，端口号可以自己设置
var num = 0;
var light_flag =false;
var receive_flag = false;
var sendMsg_flag = false;

Page({
  data:{
    hostport:'6655',
    inputIp:'192.168.135.105',
    inputPort:'5566',
    sendMsgbuff:'',
    message:'ReceiveMsg here',
    selects:['自动'],
    clickId:-1,
    sendingInterval: null, // 存储定时器
    isSending: false,      // 发送状态标志
    currentDirection: '',
    isSwitchOn: false,
    lightOffMsg:'0'
  },

  changeColor:function(res) {
    if (this.data.clickId == res.currentTarget.id) {
      this.setData({
        clickId:-1
      })
      return;
    } else {
      this.setData({
        clickId:res.currentTarget.id
      })
    }
  },
    /**
    * 输入进来的ip地址，端口号和要发送的信息
    */
  addIp: function(res) {
    this.setData({
      inputIp:res.detail.value
    })
    // this.data.inputIp=res.detail.value
  },

  /*休眠函数*/
  sleep: function(milSec) {
    return new Promise(resolve => {
    setTimeout(resolve, milSec)
    })
  },

  onLoad() {
    var that = this;

    udp.onMessage(function (res) {
      console.log(res);
      var unit8Arr = new Uint8Array(res.message);
      var encodedString = String.fromCharCode.apply(null, unit8Arr),
      decodedString = decodeURIComponent(escape(encodedString)); //防止中文乱码
      that.setData({
        message:decodedString
      })
      /*接收到消息在界面上显示*/
      if (that.data.message != 'ReceiveMsg here') {
        receive_flag = true;
        sendMsg_flag = true;
      }
    });
    /*监听数据包消息*/
    udp.onListening(function (res) {
      console.log(res);
    });
  },
  
  //判断输入数据的有效性
  JudgeDataValidity:function(){
    if (!this.data.inputIp) {
      wx.showModal({
        title: '提示',
        content:'请输入要连接设备的IP',
      })
      return false
    } 
    else {
      return true
    }
  },

  SendMsg: function SendMsg() {
    light_flag = false;
    receive_flag = false;
    if (this.JudgeDataValidity()) {
      udp.send({
        address:this.data.inputIp,
        port:this.data.inputPort,
        message:this.data.sendMsgbuff,
      });
      /*设置延时等待对端数据过来 */
      setTimeout(function(){
        /*发送按键按下，没有接收到对端发来数据的界面显示*/
        if (!receive_flag) {//延时函数时间内，如果接收到数据会改变receive_flag状态
          wx.showToast({
            title: '发送消息失败！',
          })
        }
      }, 200);
    }
  },
  // 按下开始持续发送
  startSending: function(e) {
    const direction = e.currentTarget.dataset.dir;
    this.setData({ 
      isSending: true,
      currentDirection: direction 
    });
    
    // 立即发送第一条指令
    this.sendCommand(direction);
    
    // 设置持续发送
    // this.setData({
    //   sendingInterval: setInterval(() => {
    //     if (this.data.isSending) {
    //       this.sendCommand(this.data.currentDirection);
    //     }
    //   }, 500) // 200ms发送间隔
    // });
  },

  // 松开时发送0并停止
  stopSending: function() {
    if (this.data.isSending) {
      // 先发送停止指令0
      this.sendCommand('stop');
      
      // 停止持续发送
      this.setData({ isSending: false });
      clearInterval(this.data.sendingInterval);
      this.setData({ sendingInterval: null });
    }
  },

  // 统一发送指令方法
  sendCommand: function(type) {
    const commands = {
      'up': '1',
      'left': '2',
      'right': '3',
      'down': '4',
      'up_e':'5',
      'down_e':'6',
      'send_e':'7',
      'auto_e':'8',
      'auto_d':'9',
      'stop': '0' 
    };
    if (this.JudgeDataValidity()) {
      udp.send({
        address: this.data.inputIp,
        port: parseInt(this.data.inputPort),
        message: commands[type],
      });
      console.log('发送指令:', commands[type]);
    }
  },
  SendAuto: function(e) {
    const isOn = e.detail.value // 获取当前状态(true/false)
    this.setData({
        isSwitchOn: isOn
    })
    if(isOn&&this.JudgeDataValidity()) {
        this.sendCommand('auto_e')
    } else {
        this.sendCommand('auto_d')
    }
  },
  unloadPage:function(){
    udp.send({
      address:this.data.inputIp,
      port:this.data.inputPort,
      message:this.data.lightOffMsg,
    });
  },
  /**
   * 生命周期函数--监听页面初次渲染完成
   */
  onReady: function () {

  },

  /**
   * 生命周期函数--监听页面显示
   */
  onShow: function () {

  },

  onUnload:function() {
    this.unloadPage();
    // udp.close();//退出页面时将socket关闭
  }
})

