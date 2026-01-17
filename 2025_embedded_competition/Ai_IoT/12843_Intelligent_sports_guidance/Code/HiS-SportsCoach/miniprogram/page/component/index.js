// onShow函数到底在干什么？
Page({
  onShow() {
    wx.reportAnalytics('enter_home_programmatically', {})

    // http://tapd.oa.com/miniprogram_experiment/prong/stories/view/1020425689866413543
    if (wx.canIUse('getExptInfoSync')) {
      console.log('getExptInfoSync expt_args_1', wx.getExptInfoSync(['expt_args_1']))
      console.log('getExptInfoSync expt_args_2', wx.getExptInfoSync(['expt_args_2']))
      console.log('getExptInfoSync expt_args_3', wx.getExptInfoSync(['expt_args_3']))
    }
    if (wx.canIUse('reportEvent')) {
      wx.reportEvent('expt_event_1', {expt_data: 1})
      wx.reportEvent('expt_event_2', {expt_data: 5})
      wx.reportEvent('expt_event_3', {expt_data: 9})
      wx.reportEvent('expt_event_4', {expt_data: 200})

      wx.reportEvent('weexpt_event_key_1', {option_1: 1, option_2: 10, option_str_1: 'abc'})
      wx.reportEvent('weexpt_event_key_1', {option_1: 'abc', option_2: '1000', option_str_1: '1'})
    }
  },
  onShareAppMessage() {
    return {
      title: 'HiS专业运动指导',
      path: 'page/component/index'
    }
  },
  onShareTimeline() {
    'HiS专业运动指导'
  },

  data: {
    list: [
      {
        id: 'sports1',
        name: '侧平举'
      }, {
        id: 'sports2',
        name: '站姿上举'
      }, {
        id: 'sports3',
        name: '深蹲'
      }, {
        id: 'sports4',
        name: '俯卧撑'
      }, {
        id: 'sports5',
        name: '仰卧起坐'
      }, {
        id: 'sports6',
        name: '臀桥'
      }, {
        id: 'sports7',
        name: '开合跳'
      }, {
        id: 'sports8',
        name: '高抬腿'
      }, {
        id: 'sports9',
        name: '登山跑'
      }, {
        id: 'sports10',
        name: '箭步跳'
      }, {
        id: 'sports11',
        name: '波比跳'
      }, {
        id: 'sports12',
        name: '马步蹲'
      }, {
        id: 'sports13',
        name: '平板支撑'
      }, {
        id: 'sports14',
        name: '侧平板支撑'
      }
    ],
    theme: 'light'
  },

  onLoad() {
    this.setData({
      theme: wx.getSystemInfoSync().theme || 'light'
    })

    if (wx.onThemeChange) {
      wx.onThemeChange(({theme}) => {
        this.setData({theme})
      })
    }
  },
})
