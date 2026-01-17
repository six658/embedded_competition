Page({
  data: {
    historyList: []
  },

  onLoad() {
    this.loadHistory();
  },

  loadHistory() {
    const history = wx.getStorageSync('history') || [];
    this.setData({ historyList: history });
  }
});
