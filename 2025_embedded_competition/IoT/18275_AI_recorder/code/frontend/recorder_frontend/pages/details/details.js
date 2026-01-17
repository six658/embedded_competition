const { API_ENDPOINTS } = require('../../config');


Page({
  data: {
    record: {},
    isPlaying: false,
    transcribeResult: '',
    showTranscribeResult: true,
    showAIInput: false,
    showAIResult: false,
    aiInput: '',
    aiResult: '',
    audioContext: null,
    isLoading: false
  },

  onLoad(options) {
    // 解析传入的record数据
    const record = JSON.parse(decodeURIComponent(options.record));
  
    console.log('详情页record:', record);
    this.setData({ record });
    
    // 创建音频上下文
    this.audioContext = wx.createInnerAudioContext();
    this.audioContext.src = record.url; // 假设record对象中包含url字段
    
    console.log('音频URL:', record.url);
    
    // 监听音频播放结束
    this.audioContext.onEnded(() => {
      this.setData({ isPlaying: false });
    });

    this.audioContext.onError((res) => {
      console.error('音频播放错误', res);
      wx.showToast({ title: '音频播放失败', icon: 'none' });
    });


  },

  onUnload() {
    // 页面卸载时停止播放并释放资源
    if (this.audioContext) {
      this.audioContext.stop();
      this.audioContext.destroy();
    }
   
  },

  togglePlay() {
    if (this.data.isPlaying) {
      this.audioContext.pause();
    } else {
      this.audioContext.play();
    }
    this.setData({
      isPlaying: !this.data.isPlaying
    });
  },

  transcribeRecord() {
    wx.showLoading({ title: '正在转文字...' });
    
    wx.request({
      url: API_ENDPOINTS.RECORDINGS.CONVERT(this.data.record.id),
      method: 'GET',
      // data: {
      //   recording_id: this.data.record.id
      // },
      success: (res) => {
        if (res.statusCode === 200) {
          this.setData({
            transcribeResult: res.data.text
          });
        } else {
          wx.showToast({
            title: '转写失败',
            icon: 'error'
          });
        }
      },
      fail: (err) => {
        console.error('转写请求失败:', err);
        wx.showToast({
          title: '转写失败',
          icon: 'error'
        });
      },
      complete: () => {
        wx.hideLoading();
      }
    });
  },

  showTranscribe() {
    this.setData({
      showTranscribeResult: true,
      showAIInput: false,
      showAIResult: false
    });
    this.transcribeRecord();
  },

  showAI() {
    this.setData({
      showTranscribeResult: false,
      showAIInput: true,
      showAIResult: false
    });
  },

  onAIInput(e) {
    this.setData({
      aiInput: e.detail.value
    });
  },

 

  sendAIRequest() {
    const { aiInput, record } = this.data;
    if (!aiInput.trim()) {
      wx.showToast({ title: '请输入内容', icon: 'none' });
      return;
    }
    this.setData({ aiResult: '', isLoading: true });
    const url = API_ENDPOINTS.RECORDINGS.AI(record.id);
    console.log('开始发送AI请求:', { url, input: aiInput });

    wx.request({
      url,
      method: 'POST',
      header: {
        'Content-Type': 'application/json'
      },
      data: JSON.stringify({ user_input: aiInput }),
      success: (res) => {
        // 假设后端返回 { response: 'xxx' }
        if (res.statusCode === 200 && res.data && res.data.response) {
          this.setData({
            aiResult: res.data.response,
            showAIResult: true,
            isLoading: false
          });
        } else {
          wx.showToast({ title: 'AI处理失败', icon: 'error' });
          this.setData({ isLoading: false });
        }
      },
      fail: (err) => {
        console.error('AI请求失败:', err);
        wx.showToast({ title: 'AI处理失败', icon: 'error' });
        this.setData({ isLoading: false });
      }
    });
  }
 
});
