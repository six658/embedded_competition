// pages/control/control.js
var g_value = {
  IP: '192.168.3.236',       // IP地址
  PORT: 7788,   // IP端口号
  flag:{
    on_off: false,    // 是否开启小车电机
  },
  message: {
    trun: {
      on: '{"carStatus":"on"}',
      off: '{"carStatus":"off"}',
      run: '{"carStatus":"run"}',
      back: '{"carStatus":"back"}',
      left: '{"carStatus":"left"}',
      right: '{"carStatus":"right"}',
      stop: '{"carStatus":"stop"}',
    },
    auto_Mode :{
      on: '{"autoMode": 1}',
      off: '{"autoMode": 0}'
    },
    set_gears: {
      low: '{"carSpeed":"low"}',
      middle: '{"carSpeed":"middle"}',
      high: '{"carSpeed":"high"}',
    }
  },
  motor: {
    rpm: 220,    // 转速 rpm/min
    perimeter: 20,    // 大轮的周长 cm
    reduction_ratio: 48,    // 减速比（大轮：小轮） = 1:48
    out_pulse: 528,   // 编码器输出脉冲 个
    acquisition_cycle: 10 // 采集频率 Hz
  },
  timerID: {
    trun_left_ID: 0,
    trun_right_ID: 0,
    trun_run_ID: 0,
    trun_back_ID: 0,
  }
}
var udp = 0;

Page({

  /**
   * 页面的初始数据
   */
  data: {
    Value: {
      power: 0,   // 剩余电量
      speed: 0,   // 小车速度
      gears: 0,   // 小车档位
    }
  },

  onUdpMessage: function (res) {
    var that = this
    if (res.remoteInfo.size > 0) {
      // console.log('onUdpMessage() 接收数据 ' + res.remoteInfo.size + ' 字节：' + JSON.stringify(res, null, '\t'))
      // 将 ArrayBuffer类型的res.message取出来
      let unit8Arr = new Uint8Array(res.message)
      let encodedString = String.fromCharCode.apply(null, unit8Arr)
      let decodedString = decodeURIComponent(escape((encodedString))) //没有这一步中文会乱码
      // console.log('message:' + decodedString)   // 得到最终的字符串数据
      /* 获取小车的电量值 和 小车的速度值 和 档位*/
      let json = JSON.parse(decodedString)
      let speed = 0;
      if (json.carSpeed.left)
        speed = (((json.carSpeed.left * 1000) / 1936) * 0.2).toFixed(1);
      that.setData({
        Value: {
          power: (json.carPower / 12280 * 100).toFixed(0),
          speed: speed
        }
      })
    }
  },
  /**
   * 生命周期函数--监听页面加载
   */
  onLoad: function (options) {
    var that = this
    udp = wx.createUDPSocket(); // 创建UDP Socket实例
    udp.bind();   // udp绑定本机
    udp.onMessage(that.onUdpMessage)  // 指定接收事件处理函数
  },
  /**
   * 启动或关闭避障功能
   */
  onbutton_bizhang(res){
    var that = this
    if (g_value.flag.on_off == true){
      if (res.detail.value) {
        console.log("启动避障功能")
        udp.send({
          address: g_value.IP,
          port: g_value.PORT,
          message: g_value.message.auto_Mode.on
        })
        that.setData({
          Value:{
            bizhang_name: '开启'
          }
        }) 
      }
      else {
        console.log("关闭避障")
        udp.send({
          address: g_value.IP,
          port: g_value.PORT,
          message: g_value.message.auto_Mode.off
        })
        that.setData({
          Value:{
            bizhang_name: '关闭'
          }
        }) 
      }
    }
  },
  /* 启动或关闭小车
   */
  onbutton_startCar(res) {
    var that = this
    if (res.detail.value) {
      console.log("启动小车")
      g_value.flag.on_off = true;
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.on
      })
      that.setData({
        Value:{
          link_name: '启动'
        }
      }) 
    }
    else {
      console.log("关闭小车")
      g_value.flag.on_off = false;
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.off
      })
      that.setData({
        Value:{
          link_name: '关闭'
        }
      }) 
    }
  },
  /* 左转按钮 
   */
  onbutton_trunLeft_start(res) {
    // udp.send({
    //   address: g_value.IP,
    //   port: g_value.PORT,
    //   message: g_value.message.trun.on
    // })
    // console.log("1启动")
    udp.send({
      address: g_value.IP,
      port: g_value.PORT,
      message: g_value.message.trun.left
    })
    console.log("2左转")
  },
  onbutton_trunLeft_end() {
    setTimeout(()=>{
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.stop
      })
    }, 100);
    console.log("3关闭")
  },
  /* 右转按钮
   */
  onbutton_trunRight_start(res) {
    // udp.send({
    //   address: g_value.IP,
    //   port: g_value.PORT,
    //   message: g_value.message.trun.on
    // })
    // console.log("开启")
    udp.send({
      address: g_value.IP,
      port: g_value.PORT,
      message: g_value.message.trun.right
    })
    console.log("右转")
  },
  onbutton_trunRight_end() {
    setTimeout(()=>{
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.stop
      })
    }, 100);

    
    console.log("关闭")
  },
  /* 前进按钮
   */
  onbutton_trunRun_start(res) {
    // udp.send({
    //   address: g_value.IP,
    //   port: g_value.PORT,
    //   message: g_value.message.trun.on
    // })
    // console.log("开启")
    udp.send({
      address: g_value.IP,
      port: g_value.PORT,
      message: g_value.message.trun.run
    })
    console.log("前进")
  },
  onbutton_trunRun_end() {
    setTimeout(()=>{
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.stop
      })
    }, 100);
    console.log("关闭")
  },
  /* 后退按钮
   */
  onbutton_trunBack_start(res) {
    // udp.send({
    //   address: g_value.IP,
    //   port: g_value.PORT,
    //   message: g_value.message.trun.on
    // })
    // console.log("开启")
    udp.send({
      address: g_value.IP,
      port: g_value.PORT,
      message: g_value.message.trun.back
    })
    console.log("后退")
  },
  onbutton_trunBack_end() {
    setTimeout(()=>{
      udp.send({
        address: g_value.IP,
        port: g_value.PORT,
        message: g_value.message.trun.stop
      })
    }, 100);
    console.log("关闭")
  },
  /* 设置档位
   */
  onChange_setGears(res) {
    console.log(res.detail)
    switch (res.detail) {
      case 0:
        udp.send({
          address: g_value.IP,
          port: g_value.PORT,
          message: g_value.message.set_gears.low
        })
        break;

      case 1:
        udp.send({
          address: g_value.IP,
          port: g_value.PORT,
          message: g_value.message.set_gears.middle
        })
        break;

      case 2:
        udp.send({
          address: g_value.IP,
          port: g_value.PORT,
          message: g_value.message.set_gears.high
        })
        break;
      default:
        break;
    }
  },
  /* IP地址输入框 
   */
  onChange_setCarIP(res) {
    g_value.IP = res.detail
  },
})
