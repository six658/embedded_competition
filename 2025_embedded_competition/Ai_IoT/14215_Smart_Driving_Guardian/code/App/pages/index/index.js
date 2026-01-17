// pages/Huawei_IOT.js
Page({
  /**
    * 页面的初始数据
    */
   data: {
    result:'null',
    token:'null',
    shadow:'null',
    Temperture:'--', // 温度
    Humidity:'--', // 湿度
    Latitude:'--', // 经度
    Longitude:'--', // 纬度
    Light:'--', // 光
    Warn:'--', // 警报
    Door:'--', // 门
    Window:'--', // 窗
    Led:'--', // 灯
    Fan:'--', // 风
    Wet:'--', // 水
     iotdaBaseUrl: 'https://c9fe50c2bb.st1.iotda-app.cn-north-4.myhuaweicloud.com',
     iamBaseUrl: 'https://iam.cn-north-4.myhuaweicloud.com',
     timer:null,  // 定时器ID
     tokenRefreshTimer:null, // Token刷新定时器
     lastUpdate:'--:--:--',  // 最后更新时间
     _lastTapTime: 0,

     alarmAudio: null, // 音频上下文
     isAlarmPlaying: false, // 是否正在播放警报
     prevWarnState: '--', // 上一次的警报状态

     _alarmLocked: false, // 警报锁定状态，防止自动触发时被手动关闭
     _alarmTriggered: false // 标记警报是否已被触发
 },
 
 /**
  * 获取token
  */
 gettoken:function(){
   var that = this;
   wx.request({
     url:this.data.iamBaseUrl + '/v3/auth/tokens',
     //'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
     data:'{"auth": { "identity": {"methods": ["password"],"password": {"user": {"name": "hai_si","password": "hai_si123456","domain": {"name": "CSDN-lmzsby666"}}}},"scope": {"project": {"name": "cn-north-4"}}}}',
     method:'POST',
     header:{'content-type':'application/json'},
     success:(res) =>{
      var token = res.header['X-Subject-Token'] || '';//解析消息头token
       token=token.replaceAll("\"", "");
       console.log("获取token=\n"+token);//打印token
       that.settoken(token);
     //  callback && callback();
      // wx.setStorageSync('token',token);//把token写到缓存中,以便可以随时随地调用
      // console.log("获取token成功");
      // console.log(res);
     },
     fail:function(){
       console.log("获取token失败");
       that.setData({result: 'token获取失败，5秒后重试...'});
        // 5秒后重试
    //    setTimeout(() => that.gettoken(callback), 5000);
     },
     complete:function(){
       console.log("获取token完成");
     }
   })
 },
 /**
   * 自动获取token并启动数据轮询
   */
  initIoTConnection: function() {
    const that = this;
    // 清除现有定时器
    if (this.data.timer) clearInterval(this.data.timer);
    if (this.data.tokenRefreshTimer) clearInterval(this.data.tokenRefreshTimer);
    // 获取token
    this.gettoken(() => {
      // Token获取成功后启动数据轮询
      that.startDataPolling();
      // 设置Token刷新定时器（每55分钟刷新一次）
      that.data.tokenRefreshTimer = setInterval(() => {
        that.gettoken(() => {
          console.log("Token自动刷新成功");
        });
      }, 55 * 60 * 1000); // 55分钟
    });
  },
     /**
   * 传出token
   */
  settoken:function(_token){
    this.data.token=_token;
    wx.setStorageSync('token',_token);
    this.setData({result:"token认证成功"});
    // 立即获取一次设备数据
    this.getshadow();
  },
   /**
   * 启动数据轮询
   */
  startDataPolling: function() {
     // 清除旧定时器
  if (this._pollingTimer) clearTimeout(this._pollingTimer);
  // 使用链式调确保请求顺序
  const poll = () => {
    this.getshadow(() => {
      // 成功获取后设置下次轮询
      if (this._isActive) { // 新增页面活跃状态检查
        // 动态调整轮询间隔：正常时3秒，有加载中的控件时1秒
        const hasLoading = Object.keys(this.data).some(
          key => key.startsWith('_') && key.endsWith('Loading') && this.data[key]
        );
        this._pollingTimer = setTimeout(poll, hasLoading ? 1000 : 3000);
      }
    });
  };
  // 启动轮询
  this._isActive = true;
    poll();
  },
 /**
  * 获取设备影子
  */
 getshadow:function(callback = () => {}){
  const that=this;  
   var token = wx.getStorageSync('token');
   if (!token) {
    console.error("Token无效");
   // this.setData({result: '请先获取token'});
   this.initIoTConnection();
    return;
  }
   wx.request({
       url: this.data.iotdaBaseUrl + '/v5/iot/c934e889d07e43a0bc98567ec1999844/devices/6810e1fd84adf27cda53c93a_HiSpark/shadow',
       //'https://https://c9fe50c2bb.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/c934e889d07e43a0bc98567ec1999844/devices/6810e1fd84adf27cda53c93a_HiSpark/shadow',
       data:'',
       method: 'GET',
       header: {'content-type': 'application/json','X-Auth-Token':token}, 
       success:(res) => {
         //  console.log(res);//打印完整消息
          try {
            if (!res.data || !res.data.shadow || !Array.isArray(res.data.shadow) || res.data.shadow.length === 0) {
              throw new Error('影子数据格式错误');
            }
              const properties = res.data.shadow[0].reported.properties;
              console.log('最新数据:', properties);
              

        // 更新位置数据
        if (properties.Latitude && properties.Longitude) {
          this.setData({
            Latitude: properties.Latitude,
            Longitude: properties.Longitude
          });
          
          // 检查是否需要更新导航路线
          if (this.shouldUpdateNavigation(properties.Latitude, properties.Longitude)) {
            this.updateNavigationPath(properties.Latitude, properties.Longitude);
          }
        }

        // 警报状态处理
        const newWarnState = this.parseDeviceState(properties.Warn);
        
 // 强制同步云平台状态
if (newWarnState === 0) {
  // 无论锁定状态如何，当云平台警报关闭时都同步关闭
  this.setData({
    Warn: 0,
    _alarmTriggered: false,
    _alarmLocked: false
  });
  this.stopAlarm();
} else if (newWarnState === 1 && this.data.Warn !== 1) {
  // 警报触发
  this.setData({
    Warn: 1,
    _alarmTriggered: true,
    _alarmLocked: true
  });
  this.playAlarm();
}
              // 警报处理逻辑
              if (!this.data._alarmTriggered) { // 只有未触发状态下才检查警报
                const newWarnState = this.parseDeviceState(properties.Warn);
                if (newWarnState === 1) {
                  // 触发警报
                  this.triggerAlarm();
                }
              }

    const newData = {
              Temperture: properties.Temperture ?? '--',
              Humidity: properties.Humidity ?? '--',
              Latitude: properties.Latitude ?? '--',
              Longitude: properties.Longitude ?? '--',
              Light: properties.Light ?? '--',
              //Warn: properties.Warn ?? '--',
              Door: that.parseDeviceState(properties.Door),
              Window: that.parseDeviceState(properties.Window),
              Led: that.parseDeviceState(properties.Led),
              Fan: that.parseDeviceState(properties.Fan),
              Wet: that.parseDeviceState(properties.Wet),
              //lastUpdate: `${new Date().getHours()}:${new Date().getMinutes()}:${new Date().getSeconds()}`,
             // _lastUpdate: Date.now(), // 添加时间戳强制更新
              result: '数据已更新',
              _forceRefresh: Date.now() // 强制刷新标记
            };
            // 如果控件未被锁定，才更新开关状态
          Object.keys(this.data).forEach(key => {
            if (key.startsWith('_') && key.endsWith('Locked')) {
              const prop = key.slice(1, -7);
              if (!this.data[key]) {  // 只有未锁定的控件才更新
                newData[prop] = this.parseDeviceState(properties[prop]);
              }
            }
          });
          that.setData(newData);
           // that.setData(newData, () => {
           //   wx.nextTick(() => {
            //    console.log('UI已强制刷新');
           //   });
         //   });
         } catch (error) {
            console.error('数据解析错误:', error);
            that.setData({result: '数据解析错误'});
          }
      },
      fail: (err) => {
        console.error('请求失败:', err);
        // 指数退避重试
        that.retryCount = that.retryCount || 0;
        const delay = Math.min(3000 * Math.pow(2, that.retryCount), 30000);
        setTimeout(() => {
          that.retryCount++;
          that.getshadow(callback);
        }, delay);
      },
      complete: () => {
        that.retryCount = 0;
        callback(); // 确保callback存在
      }
   });
},
 /**
  * settoken:调用gettoken函数获取settoken函数来更新data的token获取token之后调用获取设备影子getshadow函数
  */
 settoken:function(_token){
   this.data.token=_token;
   wx.setStorageSync('token', _token);
   this.setData({result:"token认证成功"});
   this.getshadow();//获取设备影子
 },
 /**
 * 播放警报声
 */
playAlarm: function() {
  if (this.data.isAlarmPlaying) return;
  this.setData({ isAlarmPlaying: true });
   // 持续振动
   this.vibrationInterval = setInterval(() => {
    wx.vibrateShort();
  }, 1000);
  // 播放警报声
  this.data.alarmAudio.play();
  // 显示警报提示
  wx.showToast({
    title: '警报触发',
    content: '检测到安全警报，请立即处理！',
    showCancel: false,
    confirmText: '我知道了'
  });
},
/**
 * 停止警报声
 */
stopAlarm: function() {
  if (!this.data.isAlarmPlaying) return;
  this.setData({ isAlarmPlaying: false });
  this.data.alarmAudio.stop();
    // 停止振动
    if (this.vibrationInterval) {
      clearInterval(this.vibrationInterval);
      this.vibrationInterval = null;
    }
  // 隐藏警报提示
  wx.hideToast();
},

    /**
     * 设备命令下发
     */
    setCommand:function(property,value){
     // console.log(`开始下发命令, ${proterty}状态：`, value);
      var that = this;  
      var token = wx.getStorageSync('token');
      if (!token) {
        console.error("Token无效");
        this.setData({result: '请先获取token'});
        this.initIoTConnection();
        return;
      }
      // 华为云平台要求的值格式转换
       const huaweiValue = value ? "ON" : "OFF";
          // 构建符合华为云平台格式的请求数据
        var requestData = {
          "service_id": "TrafficLight",
          "command_name": property, 
          "paras": {
            "properties": {
              [property]: huaweiValue // 动态属性名和值
            }
          }
        };

      console.log("下发命令数据:", JSON.stringify(requestData, null, 2));
      // 先更新本地状态，提供即时反馈
      that.setData({
        [property]: value ? 1 : 0,
        result: `${that.getDeviceName(property)}状态更新中...`
      });
      wx.request({
        url: this.data.iotdaBaseUrl + '/v5/iot/c934e889d07e43a0bc98567ec1999844/devices/6810e1fd84adf27cda53c93a_HiSpark/commands',
        data:JSON.stringify(requestData),
          method: 'POST', 
          header: {'content-type': 'application/json','X-Auth-Token':token }, //请求的header 
          success: (res) => {  // 改为箭头函数
              // success
              console.log(`${property}下发命令成功`, res);//打印完整消息
              that.setData({
                result: `${that.getDeviceName(property)}命令已发送`,
                [`_${property}Loading`]: false  // 取消加载状态
                //[`_${property}Locked`]: false  // 解除锁定
              });
              // 立即刷新设备状态
             // that.getshadow();
          },
          fail:(err) => {  // 改为箭头函数
         console.error(`${property}命令下发失败:`, err);
         // 失败时也解除锁定，并恢复原值
        this.getshadow(() => {
          this.setData({
            [`_${property}Locked`]: false
          });
        });
        // 打印详细的错误信息
      if (err.errMsg) console.error("错误详情:", err.errMsg);
      if (err.data) console.error("服务器返回:", err.data);
      // 命令失败后恢复原状态
      that.getshadow();
      // 失败时恢复原状态
      that.setData({
        [property]: this.data[property] ? 0 : 1, // 回滚状态
        [`_${property}Loading`]: false,
        result: `${this.getDeviceName(property)}操作失败`
      });
      // 强制刷新设备状态
      that.getshadow();
          },
          complete: function() {
            // complete
            console.log("命令下发完成");//打印完整消息
           // that.setData({result:'设备命令下发完成'});
        } 
      });
  },
  getDeviceName: function(property) {
    const names = {
      Fan: '风',
      Wet: '水',
      Led: '灯',
      Door: '门',
      Window: '窗',
      Warn:'警报'
    };
    return names[property] || '设备';
  },

  // 控制开关事件处理
doorSwitchChange: function(e) {
  this.handleControlSwitch('Door', e.detail.value);
},
windowSwitchChange: function(e) {
  this.handleControlSwitch('Window', e.detail.value);
},
fanSwitchChange: function(e) {
  this.handleControlSwitch('Fan', e.detail.value);
},
wetSwitchChange: function(e) {
  this.handleControlSwitch('Wet', e.detail.value);
},
ledSwitchChange: function(e) {
  this.handleControlSwitch('Led', e.detail.value);
},

// 统一处理开关变化
handleControlSwitch: function(property, value) {
   // 防抖处理
  const currentTime  = Date.now();
  if (currentTime  - this.data._lastTapTime < 300) return;
  this.data._lastTapTime = currentTime ;

  console.log(`切换${property}状态:`, value);
  this.setData({
    [`_${property}Locked`]: true,  // 添加锁定标志
    [property]: value ? 1 : 0,
    [`${property}Loading`]: true,  // 添加加载状态
    result: `正在${value ? '开启' : '关闭'}${this.getDeviceName(property)}...`
  });
  this.setCommand(property, value);
  // 记录操作日志
  const now = new Date();
  console.log(`[${now.toLocaleTimeString()}] 用户操作: ${property} -> ${value ? 'ON' : 'OFF'}`);
},
// 添加触发警报方法
triggerAlarm: function() {
  this.setData({
    Warn: 1,
    _alarmTriggered: true,
    _alarmLocked: true
  });
  this.playAlarm();
  
  wx.showToast({
    title: '警报已触发！',
    icon: 'none',
    duration: 3000
  });
    // 立即同步到云端
    this.setCommand('Warn', true);
},
// 警报开关变化事件
alarmSwitchChange: function(e) {
  const newValue = e.detail.value;
  
  // 如果尝试打开警报开关 - 不允许
  if (newValue) {
    this.setData({ Warn: 0 });
    wx.showToast({
      title: '警报只能由系统触发',
      icon: 'none'
    });
    return;
  }
  
// 关闭警报
this.setData({
  Warn: 0,
  _alarmTriggered: false,
  _alarmLocked: false
});

// 向云端发送关闭指令
this.setCommand('Warn', false);
this.stopAlarm();

wx.showToast({
  title: '警报已解除',
  icon: 'success'
});
  // 强制刷新一次状态确保同步
  setTimeout(() => {
    this.getshadow();
  }, 1000);
},

parseDeviceState: function(value) {
  if (value === undefined || value === null) return 0;
  if (typeof value === 'string') {
    const strVal = value.toString().toUpperCase().trim();
    return (strVal === 'ON' || strVal === 'TRUE' || strVal === '1' || strVal === 'OPEN') ? 1 : 0;
  }
  return value ? 1 : 0;
},

// 检查是否需要更新导航路线
shouldUpdateNavigation: function(newLat, newLng) {
  if (!this.lastDevicePosition) return true;
  
  // 计算两点间距离（简化的平面距离计算）
  const latDiff = Math.abs(newLat - this.lastDevicePosition.latitude);
  const lngDiff = Math.abs(newLng - this.lastDevicePosition.longitude);
  
  // 如果位置变化超过0.0001度（约10米），则更新路线
  return latDiff > 0.0001 || lngDiff > 0.0001;
},

// 更新导航路径
updateNavigationPath: function(deviceLat, deviceLng) {
  this.lastDevicePosition = { latitude: deviceLat, longitude: deviceLng };
  
  // 获取用户当前位置
  wx.getLocation({
    type: 'gcj02',
    success: (res) => {
      // 调用高德地图API计算路径
      if (this.amap) {
        this.calculateRoute(res.latitude, res.longitude, deviceLat, deviceLng);
      }
    },
    fail: (err) => {
      console.error('获取用户位置失败:', err);
    }
  });
},

// 初始化高德地图
initAMap: function() {
  if (wx.require) {
    wx.require({
      src: 'https://webapi.amap.com/wx/jssdk?key=f7dada96780539b06bce69ae5f65e6ad',
      success: (module) => {
        this.amap = module;
        console.log('高德地图SDK加载成功');
      },
      fail: (err) => {
        console.error('高德地图SDK加载失败:', err);
      }
    });
  }
},

// 计算导航路线
calculateRoute: function(startLat, startLng, endLat, endLng) {
  const driving = new this.amap.Driving({
    policy: this.amap.DrivingPolicy.LEAST_TIME, // 最短时间路线
    map: this.amap.Map.getMap('deviceMap'),
    panel: 'routePanel' // 可选，显示路线信息的DOM元素ID
  });
  
  driving.search(
    [startLng, startLat],
    [endLng, endLat],
    (status, result) => {
      if (status === 'complete') {
        console.log('路线规划成功', result);
        this.drawRouteOnMap(result);
      } else {
        console.error('路线规划失败:', result);
      }
    }
  );
},

// 在地图上绘制路线
drawRouteOnMap: function(routeResult) {
  // 清除旧路线
  if (this.routePolyline) {
    this.routePolyline.setMap(null);
  }
  
  // 绘制新路线
  const path = routeResult.routes[0].steps.reduce((acc, step) => {
    return acc.concat(step.path);
  }, []);
  
  this.routePolyline = new this.amap.Polyline({
    path: path,
    isOutline: true,
    outlineColor: '#ffeeff',
    borderWeight: 1,
    strokeColor: '#3366FF',
    strokeOpacity: 1,
    strokeWeight: 6,
    lineJoin: 'round',
    lineCap: 'round',
    zIndex: 50,
    map: this.amap.Map.getMap('deviceMap')
  });
  
  // 调整视野显示完整路线
  this.amap.Map.getMap('deviceMap').setFitView([this.routePolyline]);
},

// 添加跳转方法
navigateToLookPage: function() {
  wx.navigateTo({
    url: `/pages/look/look?latitude=${this.data.Latitude}&longitude=${this.data.Longitude}`
  });
},

  /**
   * 生命周期函数--监听页面加载
   */
  onLoad:function(options) {
    this.retryCount = 0;
    // 初始化IoT连接
    this.initIoTConnection();
      // 添加简单的更新标记
  this.dataUpdateCount = 0;

    // 初始化音频上下文
    this.initAlarmAudio();
  },
/**
 * 初始化警报音频
 */
initAlarmAudio: function() {
  this.setData({
    alarmAudio: wx.createInnerAudioContext()
  });
  this.data.alarmAudio.src = '/audio/warn.mp3'; // 准备警报音效文件
  this.data.alarmAudio.loop = true; // 循环播放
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
    // 页面显示时恢复轮询
    if (!this._isActive) {
      this._isActive = true;
      this.startDataPolling();
    }
  },

  /**
   * 生命周期函数--监听页面隐藏
   */
  onHide() {
      // 页面隐藏时暂停轮询
      this._isActive = false;
  },

  /**
   * 生命周期函数--监听页面卸载
   */
  onUnload() {
  // 页面卸载时彻底清理
  this._isActive = false;
  if (this._pollingTimer) clearTimeout(this._pollingTimer);
  if (this.data.tokenRefreshTimer) clearInterval(this.data.tokenRefreshTimer);

    // 释放音频资源
    if (this.data.alarmAudio) {
      this.data.alarmAudio.destroy();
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