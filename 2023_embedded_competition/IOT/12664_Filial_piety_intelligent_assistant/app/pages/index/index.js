const tcp = getApp().globalData.socket;
import Dialog from '@vant/weapp/dialog/dialog';
import Notify from '../../miniprogram_npm/@vant/weapp/notify/notify';
Page({

    /**
     * 页面的初始数据
     */
    data: {
        active: 0,
    },
    onChange(event) {
        this.setData({ active: event.detail });
      },
    /**
     * 生命周期函数--监听页面加载
     */
    onLoad(options) {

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
        const app = getApp();
        if(app.globalData.help_flag)
        {
            Dialog.confirm({
                message: '紧急求助！',
              })
              .then(() => {
                app.globalData.help_flag = false
              })
              .catch(() => {
                app.globalData.help_flag = false
              });
        }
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

    },

    recorder:function(){
        wx.navigateTo({
            url: '/pages/recorder/recorder',
        })
    },
    medicineBox:function(){
        wx.navigateTo({
            url: '/pages/medicineBox/medicineBox',
          })
    },
    oximeter:function(){
        wx.navigateTo({
            url: '/pages/oximeter/oximeter',
          })
    },
    HealthRecord:function(){
        wx.navigateTo({
            url: '/pages/HealthRecord/HealthRecord',
          })
    },
    close:function () {
        tcp.close()
    }
})