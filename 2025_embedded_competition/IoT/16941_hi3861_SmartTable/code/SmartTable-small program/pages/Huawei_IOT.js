// pages/Huawei_IOT.js
Page({

    /**
     * 页面的初始数据
     */
    data: {
        result: '等待获取token',
        connected: false,
        led: '关',           // 确保有led字段
        brightness: 50,      // 新增亮度字段，默认50%
    },
    /**
     * 获取token按钮按下：
     */
    touchBtn_gettoken:function()
    {
        console.log("获取token按钮按下");
        this.setData({result:'获取token按钮按下'});
        this.gettoken();
    },
    /**
     * 灯光提醒开关切换
     */
    onLedSwitchChange: function(e) {
        const value = e.detail.value ? 1 : 0;
        this.setData({
            result: `灯光提醒${value === 1 ? '开' : '关'}`,
            led: value === 1 ? '开' : '关'
        });
        // 可选：关闭时重置亮度
        // if (value === 0) this.setData({ brightness: 50 });
        this.setCommand(value);
    },

    onBrightnessChange: function(e) {
        const val = e.detail.value;
        this.setData({ brightness: val });
        // 下发亮度命令
        this.setCommand(val, 'led_duty');
    },

    /**
     * 连接开关切换
     */
    onConnectSwitchChange: function(e) {
        const isConnected = e.detail.value;
        this.setData({ connected: isConnected });
        if (isConnected) {
            this.gettoken();
            // 先获取一次影子并下发命令
            this.getShadowAndSendCommand(() => {
                // 启动定时器
                this.timer = setInterval(() => {
                    this.getshadow();
                }, 2000);
            });
        } else {
            if (this.timer) {
                clearInterval(this.timer);
                this.timer = null;
            }
            this.setData({ result: '已断开连接' });
        }
    },

    /**
     * 获取设备影子并根据影子数据下发命令
     */
    getShadowAndSendCommand: function(callback) {
        var that = this;
       var token = wx.getStorageSync('token');
        wx.request({
            url: 'https://e96e2aff5a.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8355e4657e6f459bb90da100900d1b46/devices/68208c5384adf27cda57a19f_24009300029/shadow',
            data: '',
            method: 'GET',
            header: { 'content-type': 'application/json', 'X-Auth-Token': token },
            success: function(res) {
               var props = res.data.shadow[0].reported.properties;
                var led = Number(props.led);
                var led_duty = Number(props.led_duty || 0);
               // 下发led命令
                that.setCommand(led, 'led');
                // 如果led为1，再下发led_duty命令
                if (led === 1) {
                    that.setCommand(led_duty, 'led_duty');
                }
            },
            complete: function() {
                if (typeof callback === 'function') callback();
           }
        });
    },

    /**
     * 获取token
     */
    gettoken:function(){
        console.log("开始获取。。。");//打印完整消息
        var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
        wx.request({
            url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
            data:'{"auth": { "identity": {"methods": ["password"],"password": {"user": {"name": "cyc","password": "261114cyc","domain": {"name": "hid_uoykj0o2f6vf8m6"}}}},"scope": {"project": {"name": "cn-north-4"}}}}',
            method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
            header: {'content-type': 'application/json' }, // 请求的 header 
            success: function(res){// success
              // success
                console.log("获取token成功");//打印完整消息
                console.log(res);//打印完整消息
                var token='';
                token=JSON.stringify(res.header['X-Subject-Token']);//解析消息头的token
                token=token.replaceAll("\"", "");
                console.log("获取token=\n"+token);//打印token
                wx.setStorageSync('token',token);//把token写到缓存中,以便可以随时随地调用
            },
            fail:function(){
                // fail
                console.log("获取token失败");//打印完整消息
            },
            complete: function() {
                // complete
                console.log("获取token完成");//打印完整消息
            } 
        });
    },
    /**
     * 获取设备影子
     */
    getshadow:function(){
        console.log("开始获取影子");//打印完整消息
        var that=this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
        var token=wx.getStorageSync('token');//读缓存中保存的token
        wx.request({
            url: 'https://e96e2aff5a.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/	8355e4657e6f459bb90da100900d1b46/devices/68208c5384adf27cda57a19f_24009300029/shadow',
            data:'',
            method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
            header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
            success: function(res){// success
            // success
                console.log(res);//打印完整消息
                var shadow=JSON.stringify(res.data.shadow[0].reported.properties);
                console.log('设备影子数据：'+shadow);
                var distance=JSON.stringify(res.data.shadow[0].reported.properties.distance);
                var led = Number(res.data.shadow[0].reported.properties.led);
                console.log('距离='+distance+'cm');
                console.log('LED='+led);
                that.setData({
                  distance: distance,
                  led: led === 1 ? '开' : '关',
                  result: `灯光提醒${led === 1 ? '开' : '关'}`
              });
            },
            fail:function(){
                // fail
                console.log("获取影子失败");//打印完整消息
                console.log("请先获取token");//打印完整消息
            },
            complete: function() {
                // complete
                console.log("获取影子完成");//打印完整消息
            } 
        });
    },
    setCommand: function(value, type = 'led') {
        console.log("开始下发命令...");
        var that = this;
        var token = wx.getStorageSync('token');
        let commandData = {};
        if (type === 'led') {
            commandData = {
                service_id: "TrafficLight",
                command_name: "led",
                paras: { value: value }
            };
        } else if (type === 'led_duty') {
            commandData = {
                service_id: "TrafficLight",
                command_name: "led_duty",
                paras: { value: value }
            };
        }
        wx.request({
            url: 'https://e96e2aff5a.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/8355e4657e6f459bb90da100900d1b46/devices/68208c5384adf27cda57a19f_24009300029/commands',
            data: JSON.stringify(commandData),
            method: 'POST',
            header: { 'content-type': 'application/json', 'X-Auth-Token': token },
            success: function(res) {
                console.log("下发命令成功");
                console.log(res);
            },
            fail: function() {
                console.log("命令下发失败");
                console.log("请先获取token");
            },
            complete: function() {
                console.log("命令下发完成");
                that.setData({ result: '设备命令下发完成' });
            }
        });
    },

    timer: null, // 新增定时器句柄

    /**
     * 生命周期函数--监听页面加载
     */
    onLoad(options) {
        // 页面加载时不自动连接，由开关控制
    },

    /**
     * 生命周期函数--监听页面初次渲染完成
     */
    onReady() {

    },

    /**
     * 生命周期函数--监听页面显示
     */
    onShow() {

    },

    /**
     * 生命周期函数--监听页面隐藏
     */
    onHide() {

    },

    /**
     * 生命周期函数--监听页面卸载
     */
    onUnload() {
        // 页面卸载时清除定时器
        if (this.timer) {
            clearInterval(this.timer);
            this.timer = null;
        }
    },

    /**
     * 页面相关事件处理函数--监听用户下拉动作
     */
    onPullDownRefresh() {

    },

    /**
     * 页面上拉触底事件的处理函数
     */
    onReachBottom() {

    },

    /**
     * 用户点击右上角分享
     */
    onShareAppMessage() {

    }
})