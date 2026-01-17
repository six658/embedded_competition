// pages/charts/wxcharts.js
import wxCharts from '../../API/wxcharts'
Page({
  data: {},
  onLoad(){
  new wxCharts({
    canvasId: 'ringCanvas',
    type: 'ring',
    series: [{
        name: 'Right-handed call ',
        data: 1,
    }, {
        name: 'Right-typing      ',
        data: 2,
    }, {
        name: 'Left-handed call  ',
        data: 1,
    }, {
        name: 'Left-typing       ',
        data: 1,
    }, {
        name: 'Turn up the radio ',
        data: 4,
    }, {
        name: 'Drink something   ',
        data: 2,
    }, {
        name: 'Talk to passengers',
        data: 3,
    }, {
        name: 'Take the stuff    ',
        data: 1,
    }],
    
    width: 300,
    height: 300,
    dataLabel: true,
});

new wxCharts({
  canvasId: 'lineCanvas',
  type: 'line',
  categories: ['14:00', '15:00', '16:00', '17:00', '18:00', '19:00'],
  series: [{
      name: '危险驾驶',
      data: [3, 3, 7, 9, 9, 11],
      format: function (val) {
          return val.toFixed(2)
      }
  }],
  yAxis: {
      title: '异常次数',
      format: function (val) {
          return val.toFixed(2);
      },
      min: 0
  },
  width: 330,
  height: 200
});
},
  /**
   * 生命周期函数--监听页面加载
   */


  /**
   * 生命周期函数--监听页面初次渲染完成
   */
  onReady() {

  },

  /**
   * 生命周期函数--监听页面显示
   */
  onShow() {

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

  }
})