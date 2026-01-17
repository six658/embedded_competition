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
})