// pages/home/home.js
Page({

  /**
   * 页面的初始数据
   */
  data: {

  },

  /**
   * 生命周期函数--监听页面加载
   */
  onLoad: function (options) {
  },
  onbutton_goto_control(res){
    console.log(res)
    wx.navigateTo({
			url: '../control/control',
		})
  },
  onbutton_goto_nfc(res){
    console.log(res)
    wx.navigateTo({
			url: '../nfc/nfc',
		})
  },
  onbutton_goto_visual() {
    wx.navigateTo({
      url: '../visual/visual',
      success: () => {
        console.log('跳转成功');
      },
      fail: (err) => {
        console.error('跳转失败:', err);
        wx.showToast({
          title: '跳转失败，请检查路径',
          icon: 'none'
        });
      }
    });
  },
  onbutton_goto_machanical() {
    wx.navigateTo({
      url: '../machanical/machanical',
      success: () => {
        console.log('跳转成功');
      },
      fail: (err) => {
        console.error('跳转失败:', err);
        wx.showToast({
          title: '跳转失败，请检查路径',
          icon: 'none'
        });
      }
    });
  }
})