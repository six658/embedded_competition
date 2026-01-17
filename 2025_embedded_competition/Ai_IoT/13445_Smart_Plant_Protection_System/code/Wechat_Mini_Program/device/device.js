
Page({
  data: {
   DHT11T:0 
  },
  // 事件处理函数
 getinfo(){
    var that = this
        wx.request({
        url: "https://iot-api.heclouds.com/datapoint/history-datapoints?product_id=ty2YJ7iO1h&device_name=aaa",   
        header: {
          "Authorization": "version=2022-05-01&res=userid%2F434540&et=1776131100&method=sha1&sign=jw%2BcUmx8YXklWjTVP%2F0FXwvG0HY%3D" //自己的api-key
        },
        method: "GET",
        success: function (e) {
          console.log("获取成功",e)
          that.setData({
            DHT11T:e.data.data.datastreams[0].datapoints[0].value
          })
          console.log("DHT11T=",that.data.DHT11T)
        }
       });
  },


  bindViewTap1() {
    wx.navigateTo({
      url: '../OneNET/OneNET'
    })
  },
  bindViewTap2() {
    wx.navigateTo({
      url: '../OneNET/OneNET'
    })
  },
  bindViewTap3() {
    wx.navigateTo({
      url: '../OneNET/OneNET'
    })
  },
  bindViewTap4() {
    wx.navigateTo({
      url: '../OneNET/OneNET'
    })
  },
  onLoad() {
    var that = this
    that.getinfo()
  },

  update(){
    var that = this
    that.getinfo()
  },
     /**
   * 生命周期函数--监听页面显示
   */
  onShow: function () {
  
  },
  /**
   * 生命周期函数--监听页面卸载
   */
  onUnload: function () {

  },
    /**
   * 页面相关事件处理函数--监听用户下拉动作
   */
  onPullDownRefresh: function () {

  },
  
  /**
   * 页面上拉触底事件的处理函数
   */
  onReachBottom: function () {

  },


})
