// pages/oximeter/oximeter.js
import * as echarts from '../../ec-canvas/echarts';
import Toast from '@vant/weapp/toast/toast';
const app=getApp();
const tcp = getApp().globalData.socket;
var option = {
    title: {
      text: '健康状况',
      left: 'center'
    },
    legend: {
      data: ['血氧','心率'],
      top: 20,
      left: 'right',
      backgroundColor: 'transparent',
      z: 100,
      orient:'vertical'
      },
    grid: {
      containLabel: true
    },
    tooltip: {
      show: true,
      trigger: 'axis'
    },
    xAxis: {
      type: 'category',
      boundaryGap: false,
      data: app.globalData.xdata,
      axisLabel: {
        fontSize: 10 
      },
    },
    yAxis: {
      x: 'center',
      type: 'value',
      splitLine: {
        lineStyle: {
          type: 'dashed'
        }
      },
      axisLine:{
          show:true
      },
      axisTick:{
          show:true
      }
    },
    series: [{
      name: '心率',
      type: 'line',
      smooth: true,
      data: app.globalData.heart_rate_ydata
    }, {
      name: '血氧',
      type: 'line',
      smooth: true,
      data: app.globalData.ox_ydata
    }]
  };
Page({

    /**
     * 页面的初始数据
     */
    data: {
    
        ec: {
            onInit: initChart
        },
        avg_heartrate:80,
        avg_ox:100,
        heartrate_isAbnormal:false,
        avg_ox_isAbnormal:false,
        remindtime:'',
        showPopup_time:false,
        showReminderTime: false,

    },
    onChange(event){
        wx.switchTab({
          url: this.data.tabs[event.detail]
        })
    },
    showReminderTimePicker(event) {
        this.setData({
          selectedDateTime: this.data.remindtime,
          showPopup_time: true
        });
    },
    setReminderTime(event) {
        tcp.write('ox_time')
        this.setData({
            remindtime: event.detail,
            showPopup_time: false
        });
        Toast.success('设置成功');
        setTimeout(() => {
            tcp.write(this.data.remindtime)
        }, 100);
        console.log(this.data.remindtime)

      },
      onCancel() {
        this.setData({
            showPopup_time:false,
        });
      },

    /**
     * 生命周期函数--监听页面加载
     */
    onLoad: function() {
        var hr_sum=0; var ox_sum=0;
        for(let i = 0;i<6;i++)
    {
        hr_sum += app.globalData.heart_rate_ydata[i]
        ox_sum += app.globalData.ox_ydata[i]
    }
        this.setData({
            avg_heartrate : (hr_sum/6).toFixed(),
            avg_ox : (ox_sum/6).toFixed(),
        })
        if((ox_sum/6).toFixed()<90)
        {
            console.log(this.data.avg_ox_isAbnormal)
            this.setData({
                avg_ox_isAbnormal:true
            })
            console.log(this.data.avg_ox_isAbnormal)
        }
        hr_sum=0;ox_sum=0;
      },
      onClickLeft(){
        wx.navigateBack()
    }  
    
})
function initChart(canvas, width, height, dpr) {
    const chart = echarts.init(canvas, null, {
      width: width,
      height: height,
      devicePixelRatio: dpr // new
    });
    canvas.setChart(chart);
    chart.setOption(option,true);
    return chart;
}