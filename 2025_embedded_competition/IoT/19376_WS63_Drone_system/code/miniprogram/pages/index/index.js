Page({
  data: {
    showFullToken: false, // 控制显示完整Token
    isButtonPressed: false, // 按键状态（默认未按下）
    modeValue: 0, // 当前模式（0或1）
    token: '',
    // 新增华为云数据字段
    gx: null,
    gy: null,
    gz: null,
    height: null,
    distance: null,
    lastUpdateTime: null,
    statusMessage: '请先获取Token并刷新数据',
    messageType: 'info',
    autoRefresh: false,
    refreshInterval: 2000
  },

  // 选择模式
  setMode(e) {
    const mode = parseInt(e.currentTarget.dataset.mode);
    this.setData({ modeValue: mode });
    wx.showToast({ title: mode ? '遥控模式已选' : '自动模式已选', icon: 'success' });
  },

  handleButtonPress() {
    this.setData({ isButtonPressed: true });
    wx.showToast({ title: '按键已激活', icon: 'success' });
  },

  toggleTokenDisplay: function() {
    this.setData({ showFullToken: !this.data.showFullToken });
  },
  onLoad: function() {
    const app = getApp();
    // 从缓存加载Token
    const token = wx.getStorageSync('token');
    if (token) {
      app.globalData.token = token;
      this.setData({ 
        token: token,
        statusMessage: '已加载本地Token',
        messageType: 'success'
      });
    } else if (app.globalData.token) {
      this.setData({ 
        token: app.globalData.token,
        statusMessage: '已加载全局Token',
        messageType: 'success'
      });
    }
  },
  
  // 获取Token（整合华为云API）
  getToken: function() {
    wx.showLoading({ title: '获取中...', mask: true });
    
    const that = this;
    wx.request({
      url: 'https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens',
      data: {
        "auth": {
          "identity": {
            "methods": ["password"],
            "password": {
              "user": {
                "name": "FMWei",
                "password": "1234578f",
                "domain": {"name": "hid_hlw9ofik6anq331"}
              }
            }
          },
          "scope": {
            "project": {"name": "cn-north-4"}
          }
        }
      },
      method: 'POST',
      header: {'content-type': 'application/json'},
      success: function(res) {
        
        let token = res.header['X-Subject-Token'];
        const app = getApp();

        const fullToken = res.header['X-Subject-Token'];
  const displayToken = fullToken ? 
    `${fullToken.substring(0, 8)}...${fullToken.substring(fullToken.length - 8)}` : '';
  
  that.setData({
    token: fullToken,
    displayToken: displayToken // 存储处理后的显示值
  });
        // 存储Token
        app.globalData.token = token;
        wx.setStorageSync('token', token);
        that.setData({ 
          token: token,
          statusMessage: '获取Token成功',
          messageType: 'success'
        });
        
        wx.hideLoading();
        wx.showToast({ title: '获取成功', icon: 'success' });
        
        // 如果开启了自动刷新，获取token后立即开始刷新数据
        if (that.data.autoRefresh) {
          that.startAutoRefresh();
        }
      },
      fail: function() {
        that.setData({
          statusMessage: '获取Token失败',
          messageType: 'error'
        });
        wx.hideLoading();
        wx.showToast({ 
          title: '获取失败', 
          icon: 'none',
          image: '/images/icon-warning.png' 
        });
      }
    });
  },
  
  // 发送指令（整合华为云设备控制）
  sendCommand: function(e) {
    const command = e.currentTarget.dataset.command;
    if (!this.data.token) {
      wx.showToast({ 
        title: '请先获取Token', 
        icon: 'none',
        image: '/images/icon-warning.png' 
      });
      return;
    }
    
    // 添加按钮点击动画
    const button = e.currentTarget;

    
    /*wx.showLoading({ 
      title: '指令传输中...',
      mask: true 
    });*/
    
    // 构建命令参数
    let commandData = {};
    switch(command) {
      case "启动设备":
        commandData = {
          "service_id": "control",
          "command_name": "mode",
          "paras": { "mode": 'remote' }
        };
        break;
      case "配置参数":
        commandData = {
          "service_id": "control",
          "command_name": "mode",
          "paras": { "mode": 'auto' }
        };
        break;
      case "系统重启":
        commandData = {
          "service_id": "control",
          "command_name": "mode",
          "paras": { "mode": 'wxapp' }
        };
        break;
    }
    
    const that = this;
    wx.request({
      url: 'https://0b9dd05036.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a43c01ea86a4b1d95163e63c5e9a1d4/devices/683d9ad2d582f200182d4c69_ws63_dorne/commands',
      method: 'POST',
      data: commandData,
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': that.data.token
      },
      success: function(res) {
        wx.hideLoading();
        that.setData({
          statusMessage: `命令已下发`,
          messageType: 'success'
        });
        
        wx.showToast({
          title: `命令已下发`,
          icon: 'success',
          image: '/images/icon-success.png',
          duration: 1500
        });
        

      },
      fail: function() {
        wx.hideLoading();
        that.setData({
          statusMessage: '指令发送失败',
          messageType: 'error'
        });
        wx.showToast({
          title: '指令发送失败',
          icon: 'error'
        });
      }
    });
  },
  
  // 获取设备影子数据
  getShadow: function() {
    if (!this.data.token) {
      wx.showToast({ 
        title: '请先获取Token', 
        icon: 'none',
        image: '/images/icon-warning.png' 
      });
      return;
    }
    
    this.setData({
      statusMessage: '获取数据中...',
      messageType: 'info'
    });
    
    const that = this;
    wx.request({
      url: 'https://0b9dd05036.st1.iotda-app.cn-north-4.myhuaweicloud.com/v5/iot/4a43c01ea86a4b1d95163e63c5e9a1d4/devices/683d9ad2d582f200182d4c69_ws63_dorne/shadow',
      method: 'GET',
      header: {
        'content-type': 'application/json',
        'X-Auth-Token': that.data.token
      },
      success: function(res) {
        if (res.data && res.data.shadow && res.data.shadow[0]) {
          const properties = res.data.shadow[0].reported.properties;
          const now = new Date();
          const timeStr = now.toLocaleTimeString();
          
          that.setData({
            gx: properties.gx,
            gy: properties.gy,
            gz: properties.gz,
            height: properties.height,
            distance: properties.distance,
            lastUpdateTime: timeStr,
            statusMessage: '数据获取成功',
            messageType: 'success'
          });
        } else {
          that.setData({
            statusMessage: '数据解析失败',
            messageType: 'error'
          });
        }
      },
      fail: function() {
        that.setData({
          statusMessage: '获取数据失败',
          messageType: 'error'
        });
      }
    });
  },
  
  // 开始自动刷新
  startAutoRefresh: function() {
    // 先停止已有的定时器
    this.stopAutoRefresh();
    
    // 立即获取一次数据
    this.getShadow();
    
    // 设置定时器
    const timer = setInterval(() => {
      this.getShadow();
    }, this.data.refreshInterval);
    
    this.setData({
      autoRefresh: true,
      refreshTimer: timer
    });
    
    this.setData({
      statusMessage: '已开启自动刷新',
      messageType: 'success'
    });
  },
  
  // 停止自动刷新
  stopAutoRefresh: function() {
    if (this.data.refreshTimer) {
      clearInterval(this.data.refreshTimer);
    }
    
    this.setData({
      autoRefresh: false,
      refreshTimer: null
    });
    
    this.setData({
      statusMessage: '已停止自动刷新',
      messageType: 'info'
    });
  },
  
  // 切换自动刷新状态
  toggleAutoRefresh: function() {
    if (this.data.autoRefresh) {
      this.stopAutoRefresh();
    } else {
      this.startAutoRefresh();
    }
  },
  
  onUnload: function() {
    // 页面卸载时清除所有定时器
    this.stopAutoRefresh();
  }
});