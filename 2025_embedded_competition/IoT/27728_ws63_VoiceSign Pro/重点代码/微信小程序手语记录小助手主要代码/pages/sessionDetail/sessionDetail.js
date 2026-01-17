Page({
    data: {
      messages: [],
      loginTime: null,
      sessionId: null,
      loading: true,
      formattedLoginTime: "" // 新增格式化后的时间
    },
  
    onLoad(options) {
      const sessionId = options.sessionId;
      if (!sessionId) {
        wx.showToast({ title: '会话ID无效', icon: 'none' });
        setTimeout(() => wx.navigateBack(), 1500);
        return;
      }
      
      this.setData({ sessionId });
      this.loadSessionMessages(sessionId);
    },
    
    // 加载会话消息
    loadSessionMessages(sessionId) {
      this.setData({ loading: true });
      
      wx.cloud.callFunction({
        name: 'userLogin',
        data: {
          type: 'getSessionDetail',
          sessionId: sessionId
        },
        success: res => {
            if (res.result.code === 200) {
              const sessionData = res.result.data;
              // 格式化时间
              const formattedTime = this.formatTime(sessionData.loginTime);
              this.setData({ 
                messages: sessionData.messages,
                loginTime: sessionData.loginTime,
                formattedLoginTime: formattedTime, // 使用格式化后的时间
                loading: false
              });
            }else {
            wx.showToast({ title: '加载失败: ' + res.result.message, icon: 'none' });
            this.setData({ loading: false });
          }
        },
        fail: err => {
          wx.showToast({ title: '加载失败', icon: 'none' });
          this.setData({ loading: false });
        }
      });
    },
    
    // 格式化时间 - 更友好的格式
  formatTime: function(timestamp) {
    const date = new Date(timestamp);
    const now = new Date();
    const isToday = date.toDateString() === now.toDateString();
    
    if (isToday) {
      // 如果是今天，显示时间
      return `今天 ${date.getHours().toString().padStart(2, '0')}:${date.getMinutes().toString().padStart(2, '0')}`;
    } else {
      // 否则显示日期
      return `${date.getFullYear()}-${(date.getMonth()+1).toString().padStart(2, '0')}-${date.getDate().toString().padStart(2, '0')}`;
    }
  },
    
    // 返回
    goBack() {
      wx.navigateBack();
    }
  });