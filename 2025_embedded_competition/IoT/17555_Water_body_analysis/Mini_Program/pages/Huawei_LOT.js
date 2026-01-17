// pages/Huawei_LOT.js
import wxcharts from '../Components/wx-charts/wxcharts'
Page({

    /**
     * 页面的初始数据
     */
    data: {
        result: '等待获取token',
        // temperature: null,
        PH: null,
        turbidity: null,
        location:null,
        alarmStatus: '',
        time: null,
        lineChart: null,
        // temperatureData: [],
        PHData: [],
        turbidityData: [],
        timeData: []
    },

    /**
     * 获取token按钮按下：
     */
    touchBtn_gettoken: function () {
        console.log("获取token按钮按下");
        this.setData({
            result: "获取token按键按下"
        });
        this.gettoken();
    },
    /**
     * 获取设备影子按钮按下：
     */
    touchBtn_getshadow: function () {
        console.log("获取设备影子按钮按下");
        this.setData({
            result: '获取设备影子按钮按下'
        });
        this.getshadow();
    },
    /**
     * 设备命令下发按钮按下：
     */
    /**
     * 获取token
     */
    gettoken: function () {
        console.log("开始获取。。。");//打印完整消息
        var that = this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
        wx.request({
            url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
            data: '{"auth":{"identity":{"methods":["password"],"password":{"user":{"name":"tyt060330","password":"272761qa","domain":{"name":"hid_gxhtbd67nsx30mn"}}}},"scope":{"project":{"name":"cn-north-4"}}}}',
            method: 'POST', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
            header: { 'content-type': 'application/json' }, // 请求的 header 
            success: function (res) {// success
                // success
                var token = '';
                token = JSON.stringify(res.header['X-Subject-Token']);//解析消息头token
                token = token.replaceAll("\"", "");
                wx.setStorageSync('token', token);//把token写到缓存中,以便可以随时随地调用
            },
            fail: function () {
                // fail
                console.log("获取token失败");//打印完整消息
            },
            complete: function () {
                // complete
                console.log("获取token完成");//打印完整消息
            }
        });
    },
    sendDataToDatabase: function ( PH, turbidity, time) {
      wx.request({
          url: 'http://127.0.0.1:3000/saveData',
          method: 'POST',
          header: {
              'content-type': 'application/json'
          },
          data: {
              // temperature: temperature,
              PH: PH,
              turbidity: turbidity,
              time: time
          },
          success: function (res) {
              console.log('Data sent to database successfully:', res.data);
          },
          fail: function (err) {
              console.error('Error sending data to database:', err);
          }
      });
  },
  getshadow: function () {
    console.log("开始获取影子");//打印完整消息
    var that = this;  //这个很重要，在下面的回调函数中由于异步问题不能有效修改变量，需要用that获取
    var token = wx.getStorageSync('token');//读缓存中保存的token
    wx.request({
        url: 'https://5844bea542.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/18d05ae81b4a4b35981edb48b78460f1/devices/68025d379314d11851135d88_dev1/shadow',
        data: '',
        method: 'GET', // OPTIONS, GET, HEAD, POST, PUT, DELETE, TRACE, CONNECT
        header: { 'content-type': 'application/json', 'X-Auth-Token': token }, //请求的header 
        success: function (res) {// success
            var shadow = JSON.stringify(res.data.shadow[0].reported.properties);
            console.log('设备影子数据：' + shadow);
            // var temperature = JSON.stringify(res.data.shadow[0].reported.properties.temperature);
            var PH = res.data.shadow[0].reported.properties.PH;
            var turbidity = res.data.shadow[0].reported.properties.turbidity;
            var location = res.data.shadow[0].reported.properties.gpsdata;
            var eventTimeStr = res.data.shadow[0].reported.event_time;

            // 将时间戳转换为日期对象
            var formattedEventTime = eventTimeStr.replace(/(\d{4})(\d{2})(\d{2})T(\d{2})(\d{2})(\d{2})Z/, '$1-$2-$3T$4:$5:$6Z');
            var date = new Date(formattedEventTime);
            // 格式化日期时间
            var formattedTime = date.getFullYear() + '-' +
                String(date.getMonth() + 1).padStart(2, '0') + '-' +
                String(date.getDate()).padStart(2, '0') + ' ' +
                String(date.getHours()).padStart(2, '0') + ':' +
                String(date.getMinutes()).padStart(2, '0') + ':' +
                String(date.getSeconds()).padStart(2, '0');
            // console.log('温度=' + temperature + '℃');
            console.log('PH=' + PH);
            console.log('浑浊度=' + turbidity + 'NTU');
            console.log('时间=' + formattedTime);
            console.log('event_time='+res.data.shadow[0].reported.event_time);

            // 验证并转换数据
            var validPH = parseFloat(PH);
            var validTurbidity = parseFloat(turbidity);

            if (isNaN(validPH)) {
                validPH = 0; // 或者其他默认值
            }
            if (isNaN(validTurbidity)) {
                validTurbidity = 0; // 或者其他默认值
            }

            // 处理数据数组，只保留最近的20条数据
            var PHData = that.data.PHData.concat([validPH]);
            var turbidityData = that.data.turbidityData.concat([validTurbidity]);
            var timeData = that.data.timeData.concat([formattedTime]);

            if (PHData.length > 20) {
                PHData.shift();
                turbidityData.shift();
                timeData.shift();
            }

            that.setData({
                PH: validPH,
                turbidity: validTurbidity,
                time: formattedTime,
                PHData: PHData,
                turbidityData: turbidityData,
                timeData: timeData,
                location:location
            });
            that.sendDataToDatabase(validPH, validTurbidity, formattedTime);

            that.updateChart();
            // 首次获取到数据后创建图表实例
            if (!that.data.lineChart) {
                var lineChart = new wxcharts({
                    canvasId: 'lineCanvas',
                    type: 'line',
                    categories: that.data.timeData,
                    series: [
                        {
                            name: 'PH',
                            data: that.data.PHData,
                            format: function (val) {
                                return val.toFixed(2);
                            }
                        },
                        {
                            name: '浑浊度',
                            data: that.data.turbidityData,
                            format: function (val) {
                                return val.toFixed(2) + 'NTU';
                            }
                        }
                    ],
                    yAxis: {
                        title: '数据值',
                        format: function (val) {
                            return val.toFixed(2);
                        },
                        min: 0
                    },
                    width: 370,
                    height: 310,
                });
                that.setData({
                    lineChart: lineChart
                });
            }
        },
        fail: function () {
            // fail
            console.log("获取影子失败");//打印完整消息
        },
        complete: function () {
            // complete
            console.log("获取影子完成");//打印完整消息
        }
    });
},
    //实时获取影子数据
    startRealTimeFetch: function () {
        //每隔一段时间2秒获取影子数据的函数
        setInterval(() => {
            this.getshadow();
        }, 2000);
    },

    updateChart: function () {
        var lineChart = this.data.lineChart;
        if (lineChart) {
            lineChart.updateData({
                categories: this.data.timeData,
                series: [
                    // {
                    //     name: '温度',
                    //     data: this.data.temperatureData,
                    //     format: function (val) {
                    //         return val.toFixed(2) + '℃';
                    //     }
                    // },
                    {
                        name: 'PH',
                        data: this.data.PHData,
                        format: function (val) {
                            return val.toFixed(2);
                        }
                    },
                    {
                        name: '浑浊度',
                        data: this.data.turbidityData,
                        format: function (val) {
                            return val.toFixed(2) + 'NTU';
                        }
                    }
                ]
            });
        }
    },

    /**
     * 生命周期函数--监听页面加载
     */
    onLoad(options) {
        this.gettoken();
        this.getshadow();
        // this.startRealTimeFetch();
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