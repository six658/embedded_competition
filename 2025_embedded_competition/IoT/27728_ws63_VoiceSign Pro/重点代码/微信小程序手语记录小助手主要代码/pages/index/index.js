Page({
    data: {
      messageList: Array(30).fill(null) // 调整为30个空位
    },
    
    onLoad: function() {
      console.log('页面加载');
      this.updateMessageList();
    },
    
    // 更新消息列表
    updateMessageList: function() {
      const app = getApp();
      const messages = app.globalData.messages || [];
      
      // 创建新的消息列表
      const newList = [];
      
      // 填充最新消息（从新到旧）
      for (let i = 0; i < 30; i++) {
        if (i < messages.length) {
          newList[i] = messages[i]; // 最新消息在数组开头
        } else {
          newList[i] = null; // 空位
        }
      }
      
      this.setData({
        messageList: newList
      });
    },
    
    // 清空消息列表
    clearMessages: function() {
      const app = getApp();
      app.globalData.messages = [];
      this.updateMessageList();
      wx.showToast({
        title: '消息已清空',
        icon: 'success'
      });
    },
    
    // 返回登录页面并保存会话
    goToLogin: function() {
      const app = getApp();
      
      // 保存当前会话到云端
      app.saveSessionToCloud();
      
      // 重置全局数据
      app.globalData.sessionId = null;
      app.globalData.loginTime = null;
      
      wx.navigateTo({
        url: '/pages/login/login'
      });
    },
    
    // 跳转到历史记录页面
    goToHistory: function() {
      wx.navigateTo({
        url: '/pages/history/history'
      });
    }
  });