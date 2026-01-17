import Dialog from '@vant/weapp/dialog/dialog';
import Notify from '../../miniprogram_npm/@vant/weapp/notify/notify';
const tcp = getApp().globalData.socket;
const app = getApp()
let counter = 0; // 计数器，用于命名录音文件

Page({
  data: {
    InputBottom: 0,
    inputValue: '', // 输入框的值
    chatList: [], // 聊天消息列表
    timer:''
  },

  onClickLeft() {
    wx.navigateTo({
      url: '/pages/index/index',
    });
  },

  InputFocus(e) {
    this.setData({
      InputBottom: e.detail.height
    });
  },

  InputBlur(e) {
    this.setData({
      InputBottom: 0
    });
  },

  inputChange(event) {
    this.setData({
      inputValue: event.detail.value
    });
  },

  onLoad(options) {
    var that = this;
    that.recorder = wx.getRecorderManager();
    that.fs = wx.getFileSystemManager();
    this.loadRecordings(); // 加载录音文件
  },

  onShow() {
  },

  onUnload: function () {
  },

  start() {
    this.recorder.start({
      duration: 60000,
      sampleRate: 16000,
      numberOfChannels: 1,
      encodeBitRate: 96000,
      format: 'wav',
      frameSize: 50,
      audioSource: 'auto'
    });

    Dialog.confirm({
      message: '正在录音...',
    })
      .then(() => {
        this.complete();
        Notify({ type: 'success', message: '录音完成' });
      })
      .catch(() => {
        this.stop();
        Notify({ type: 'warning', message: '取消录音' });
      });
  },

  stop() {
    this.recorder.stop();
    // 获取录音的时长，更新录音时长显示
    let fileName = `${wx.env.USER_DATA_PATH}/myvideo${counter}.wav`;
    this.recorder.onStop((res) => {
      counter++;
      if (counter > 50) {
        counter = 0;
      }
      this.fs.saveFile({
        tempFilePath: res.tempFilePath,
        filePath: fileName,
        success: function (res) {
          console.log("保存成功");
        }
      });
    });
  },

  play(event) {
    const { id, isself } = event.currentTarget.dataset;
    console.log( event.currentTarget.dataset)
    let fileName;
    if (isself) {
      fileName = `${wx.env.USER_DATA_PATH}/myvideo${id}.wav`;
    } else {
      fileName = `${wx.env.USER_DATA_PATH}/receive${id}.wav`;
    }
    console.log(fileName);

    // 获取 context 实例
    const innerAudioContext = wx.createInnerAudioContext();

    // 是否自动播放
    innerAudioContext.autoplay = true;

    // 设置音频文件的路径
    innerAudioContext.src = fileName;

    innerAudioContext.onPlay(() => console.log('开始播放'));
  },

  complete() {
    this.stop();
    setTimeout(() => {
        this.upload();
    }, 500); 
    const that = this;

    const voiceMessage = {
      id: counter, // 消息 ID
      content: '', // 空字符串或其他你希望显示的内容
      date: formatDate(new Date()), // 使用格式化后的日期作为聊天内容的日期
      isSelf: true, // 是否是自己发送的消息
      avatar: 'https://cdn-us.imgs.moe/2023/07/17/64b5022b02820.png', // 发送方的头像 URL
    };

    // 添加新的聊天内容到聊天消息列表
    const chatList = that.data.chatList.concat(voiceMessage);

    // 更新页面数据
    that.setData({
      chatList,
      inputValue: '' // 清空输入框内容
    });

    wx.pageScrollTo({
      scrollTop: 99999, // 设置一个足够大的值，保证页面滚动到最底部
      duration: 300 // 滚动动画的时长，单位为毫秒
    });
  },

  upload: function () {
    let fileName = `${wx.env.USER_DATA_PATH}` + '/myvideo' + (counter-1) + '.wav';
    let that = this
    that.fs.readFile({
      filePath: fileName,
      success: function (res) {
        console.log(res.data)
        var chunkSize = 256;
        var chunks = [];
        var data = res.data
        tcp.write('start')
        setTimeout(function () {
          for (var i = 0; i < data.byteLength; i += chunkSize) { //注意是bytelength  因为返回的是字节数组arraybuffer
            chunks.push(data.slice(i, i + chunkSize));
          }
          for (var j = 0; j < chunks.length; j++) {
            tcp.write(chunks[j])
          }
        }, 1000)
        setTimeout(function () {
          tcp.write('ok')
        }, 10000)
        clearTimeout()
      },
      fail(res){
          console.error(res)
      }
    })
  },

  goBack() {
    wx.navigateBack({
      delta: 1 // 返回的页面层数
    });
  },

  loadRecordings() {
    let fileIndex = 0;
    let recordings = [];
    let fileName;
    while (true) {
      if(fileIndex>app.globalData.receive_cnt-1)
      {break;}
      try {
        fileName = `${wx.env.USER_DATA_PATH}/receive${fileIndex}.wav`;
        this.fs.accessSync(fileName);
        recordings.push({
          id: fileIndex,
          content: '',
          date: app.globalData.dateString,
          isSelf: false,
          avatar: 'https://cdn-us.imgs.moe/2023/07/17/64b501fee8d28.png',
        });
        fileIndex++;
        
      } catch (error) {
        break;
      }
    }
    const chatList = recordings.concat(this.data.chatList);
    this.setData({
      chatList
    });
  },
});

// 格式化日期为年月日时分
function formatDate(date) {
  const year = date.getFullYear();
  const month = formatNumber(date.getMonth() + 1);
  const day = formatNumber(date.getDate());
  const hours = formatNumber(date.getHours());
  const minutes = formatNumber(date.getMinutes());
  return `${year}-${month}-${day} ${hours}:${minutes}`;
}

// 补全数字位数，个位数前面加 0
function formatNumber(num) {
  return num < 10 ? `0${num}` : num;
}