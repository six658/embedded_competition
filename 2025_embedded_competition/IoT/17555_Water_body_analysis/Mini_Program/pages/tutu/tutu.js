// pages/tutu/tutu.js
import wxcharts from '../../Components/wx-charts/wxcharts'
Page({
  data: {
    chartData: [], // 存储数据库数据
    lineChart: null // 折线图实例
  },

  onLoad() {
    wx.request({
      method: 'GET',
      url: 'http://192.168.43.158:3000/getUser', // 替换实际接口
      data:{

      },
      success: (res) => {
        console.log(res);
        const chartData = res.data;
        this.setData({ chartData });
        this.drawLineChart(chartData); // 绘制折线图
      },
      fail: () => console.log('数据获取失败')
    });
  },

  drawLineChart(data) {
    const windowInfo = wx.getWindowInfo(); // 新 API 获取窗口信息
    const windowWidth = windowInfo.windowWidth; // 提取宽度
    const categories = []; // x 轴（时间）
    // const tempData = []; // 温度
    const phData = []; // PH
    const turbData = []; // 浊度

    // 提取数据
    data.forEach(item => {
      categories.push(item.colltime.split('T')[0]); // 只取日期部分（2025-05-29）
      // tempData.push(Number(item.temperature)); // 转换为数字
      phData.push(Number(item.PH));
      turbData.push(Number(item.turbidity));
    });

    // 绘制折线图
    this.data.lineChart = new wxcharts({
      canvasId: 'lineCanvas',
      type: 'line',
      categories, // x 轴时间
      series: [
        // { name: '温度', data: tempData, format: val => val.toFixed(1) },
        { name: 'PH值', data: phData, format: val => val.toFixed(1) },
        { name: '浊度', data: turbData, format: val => val.toFixed(1) }
      ],
      yAxis: { title: '数值', min: 0 },
      xAxis: { disableGrid: false },
      width: windowWidth,
      height: 400 // 调整高度以适应多系列
    });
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
})