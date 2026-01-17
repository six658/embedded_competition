// pages/machanical/machanical.js
Page({
  data: {
    // 机械臂状态数据（仅用于展示，无实际功能）
    armStatus: '就绪',
    currentAction: '无操作',
    // 模拟的操作历史记录
    actionHistory: []
  },

  // 按钮点击事件（仅做界面反馈，无实际通信）
  controlArm(e) {
    const action = e.currentTarget.dataset.action;
    const actionMap = {
      'up': '上升',
      'down': '下降',
      'left': '左移',
      'right': '右移',
      'grab': '抓取',
      'release': '释放'
    };
    
    // 更新界面状态
    this.setData({
      currentAction: actionMap[action] || action,
      armStatus: '执行中'
    });
    
    // 添加到操作历史
    const historyItem = {
      id: Date.now(),
      action: actionMap[action] || action,
      time: new Date().toLocaleTimeString()
    };
    this.data.actionHistory.unshift(historyItem);
    this.setData({ actionHistory: this.data.actionHistory });
    
    // 模拟操作延迟
    setTimeout(() => {
      this.setData({ armStatus: '就绪' });
    }, 1000);
  },

  // 清空历史记录（伪功能）
  clearHistory() {
    this.setData({ actionHistory: [] });
    wx.showToast({ title: '历史记录已清空', icon: 'success' });
  },

  onLoad(options) {
    // 模拟加载过程
    wx.showLoading({ title: '初始化界面' });
    setTimeout(() => {
      wx.hideLoading();
      wx.showToast({ title: '机械臂控制界面就绪', icon: 'none' });
    }, 800);
  }
});