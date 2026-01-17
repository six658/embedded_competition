Page({
  data: {
    userInput: '',
    messages: [
      {
        sender: 'assistant',
        text: '你好！我是农田智能管理助手，可以帮你解答农田管理、作物生长等问题。',
        time: ''
      }
    ],
    isLoading: false,
    scrollTop: 0,
    currentAssistantMessage: null
  },

  onLoad() {
    const time = this.getTime();
    this.setData({
      'messages[0].time': time
    });
  },

  onInput(e) {
    this.setData({ userInput: e.detail.value });
  },

  sendMessage() {
    const msg = this.data.userInput.trim();
    if (!msg || this.data.isLoading) return;

    const newUserMessage = {
      sender: 'user',
      text: msg,
      time: this.getTime()
    };

    const messages = [...this.data.messages, newUserMessage];

    this.setData({
      messages,
      userInput: '',
      isLoading: true
    });

    this.scrollToBottom();

    const tempAssistantMsg = {
      sender: 'assistant',
      text: '思考中...',
      time: this.getTime()
    };

    this.setData({
      messages: [...messages, tempAssistantMsg],
      currentAssistantMessage: tempAssistantMsg
    });

    this.scrollToBottom();
    this.callAIStream(msg);
  },

  callAIStream(msg) {
    const that = this;

    wx.request({
      url: 'https://api.siliconflow.cn/v1/chat/completions',
      method: 'POST',
      header: {
        'Authorization': 'Bearer sk-wlwxsmcyxrjvgnoxhnajvzhtukopdmwmannilqrjugtglphx',
        'Content-Type': 'application/json'
      },
      data: {
        model: "Qwen/QwQ-32B",
        messages: [
          {
            role: "system",
            content: "你是一个专业的农田智能管理助手，可以解答有关农业技术、植物生长、气候变化对农作物的影响、土壤管理、灌溉系统、病虫害防治等问题。"
          },
          {
            role: "user",
            content: msg
          }
        ],
        stream: false,
        max_tokens: 1024,
        temperature: 0.7,
        top_p: 0.8
      },
      success(res) {
        const content = res.data.choices?.[0]?.message?.content || 'AI 暂无回复';
        const updatedMsg = {
          sender: 'assistant',
          text: content,
          time: that.getTime()
        };

        const messages = that.data.messages.slice(0, -1).concat(updatedMsg);
        that.setData({
          messages,
          isLoading: false
        });
        that.scrollToBottom();
      },
      fail(err) {
        console.error('请求失败:', err);
        const messages = that.data.messages.slice(0, -1);
        that.setData({
          messages,
          isLoading: false
        });
        that.addAssistantMessage('服务请求失败，请稍后重试。');
      }
    });
  },

  addAssistantMessage(text) {
    this.setData({
      messages: [...this.data.messages, {
        sender: 'assistant',
        text,
        time: this.getTime()
      }],
      isLoading: false
    });
    this.scrollToBottom();
  },

  getTime() {
    const now = new Date();
    return `${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}`;
  },

  scrollToBottom() {
    this.setData({
      scrollTop: 999999
    });
  },

  onUnload() {},
  onHide() {}
});
