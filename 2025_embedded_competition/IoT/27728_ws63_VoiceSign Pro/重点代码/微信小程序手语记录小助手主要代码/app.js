App({
    globalData: {
      userInfo: null,
      messages: [],
      sessionId: null, // 新增会话ID
      loginTime: null  // 新增登录时间
    },
  
    onLaunch: async function() {
      console.log('小程序启动');
      
      // 初始化云开发
      wx.cloud.init({
        env: 'cloud1-4g00463x39a6dc06',
        traceUser: true
      });
      
      // 从本地存储加载用户信息
      const storedUserInfo = wx.getStorageSync('userInfo');
      if (storedUserInfo) {
        this.globalData.userInfo = storedUserInfo;
      }
      
      // 不加载历史消息（每次登录重新开始）
    },
  
    // 开始新会话
    startNewSession: function(username) {
      this.globalData.messages = []; // 清空消息
      this.globalData.sessionId = Date.now().toString(); // 生成唯一会话ID
      this.globalData.loginTime = new Date().toISOString(); // 记录登录时间
      
      // 初始化UDP服务
      this.initUdpService();
      
      // 添加系统消息
      this.addSystemMessage(`新会话已启动 - ${username}`);
    },
  
    // 初始化UDP服务
    initUdpService: async function() {
      try {
        // 关闭旧Socket（如果存在）
        if (this.udpSocket) {
          this.udpSocket.close();
        }
        
        this.udpSocket = wx.createUDPSocket();
        console.log('UDP Socket创建成功');
        
        this.setupListeners();
        await this.udpSocket.bind(6789);
        console.log('绑定到端口6789');
        this.addSystemMessage('UDP服务初始化完成');
        
      } catch (err) {
        console.error('UDP初始化失败:', err);
        this.addSystemMessage(`UDP初始化失败: ${err.errMsg || err.message}`);
      }
    },
  
    // 更新全局用户信息
    setUserInfo(userInfo) {
      this.globalData.userInfo = userInfo;
      wx.setStorageSync('userInfo', userInfo);
    },
  
    // 设置UDP监听器
    setupListeners: function() {
      const app = this;
      
      this.udpSocket.onListening(() => {
        console.log('✅ UDP开始监听');
        app.addSystemMessage('开始监听端口6789');
      });
      
      this.udpSocket.onError((err) => {
        console.error('❌ UDP错误:', err);
        app.addSystemMessage(`UDP错误: ${err.errMsg}`);
      });
      
      this.udpSocket.onMessage((res) => {
        try {
          if (!res.message || res.message.byteLength === 0) {
            app.addSystemMessage('收到空数据包');
            return;
          }
          
          const uint8Array = new Uint8Array(res.message);
          const message = this.decodeUtf8(uint8Array);
          
          app.clientAddress = res.remoteInfo.address;
          app.clientPort = res.remoteInfo.port;
          app.addReceivedMessage(message);
          
        } catch (err) {
          console.error('❌ 消息处理失败:', err);
          app.addSystemMessage(`消息处理失败: ${err.message}`);
          
          if (res.message) {
            const uint8Array = new Uint8Array(res.message);
            let hexString = '';
            for (let i = 0; i < Math.min(uint8Array.length, 20); i++) {
              hexString += uint8Array[i].toString(16).padStart(2, '0') + ' ';
            }
            app.addSystemMessage(`原始数据(HEX): ${hexString}...`);
          }
        }
      });
    },
    
    // 解码UTF-8数据
    decodeUtf8: function(uintArray) {
      if (typeof wx.arrayBufferToString === 'function') {
        try {
          return wx.arrayBufferToString(uintArray.buffer);
        } catch (e) {}
      }
      
      if (typeof TextDecoder !== 'undefined') {
        try {
          return new TextDecoder('utf-8').decode(uintArray);
        } catch (e) {}
      }
      
      try {
        const base64 = wx.arrayBufferToBase64(uintArray);
        const decoded = decodeURIComponent(escape(atob(base64)));
        return decoded;
      } catch (e) {}
      
      return this.customUtf8Decode(uintArray);
    },
    
    // 自定义UTF-8解码器
    customUtf8Decode: function(uintArray) {
      let str = '';
      let i = 0;
      
      while (i < uintArray.length) {
        const c = uintArray[i];
        
        if (c < 0x80) {
          str += String.fromCharCode(c);
          i++;
        }
        else if (c < 0xE0) {
          if (i + 1 >= uintArray.length) break;
          const c2 = uintArray[i + 1];
          str += String.fromCharCode(((c & 0x1F) << 6) | (c2 & 0x3F));
          i += 2;
        }
        else if (c < 0xF0) {
          if (i + 2 >= uintArray.length) break;
          const c2 = uintArray[i + 1];
          const c3 = uintArray[i + 2];
          str += String.fromCharCode(
            ((c & 0x0F) << 12) | 
            ((c2 & 0x3F) << 6) | 
            (c3 & 0x3F)
          );
          i += 3;
        }
        else if (c < 0xF8) {
          if (i + 3 >= uintArray.length) break;
          const c2 = uintArray[i + 1];
          const c3 = uintArray[i + 2];
          const c4 = uintArray[i + 3];
          const code = ((c & 0x07) << 18) | ((c2 & 0x3F) << 12) | 
                       ((c3 & 0x3F) << 6) | (c4 & 0x3F);
          str += String.fromCharCode(
            0xD800 + (code - 0x10000 >> 10),
            0xDC00 + (code - 0x10000 & 0x3FF)
          );
          i += 4;
        }
        else {
          str += '�';
          i++;
        }
      }
      
      return str;
    },
    
    // 添加收到的消息
    addReceivedMessage: function(message) {
      this.globalData.messages.unshift({
        type: 'received',
        content: message,
        timestamp: new Date().toLocaleTimeString()
      });
      
      // 限制消息数量为30条
      if (this.globalData.messages.length > 30) {
        this.globalData.messages.pop();
      }
      
      this.notifyPageUpdate();
    },
    
    // 添加系统消息
    addSystemMessage: function(content) {
      this.globalData.messages.unshift({
        type: 'system',
        content: content,
        timestamp: new Date().toLocaleTimeString()
      });
      
      // 限制消息数量为30条
      if (this.globalData.messages.length > 30) {
        this.globalData.messages.pop();
      }
      
      this.notifyPageUpdate();
    },
    
    // 保存当前会话到云端
    saveSessionToCloud: function() {
      if (!this.globalData.sessionId || !this.globalData.userInfo) return;
      
      const sessionData = {
        sessionId: this.globalData.sessionId,
        username: this.globalData.userInfo.username,
        loginTime: this.globalData.loginTime,
        messages: this.globalData.messages,
        saveTime: new Date().toISOString()
      };
      
      wx.cloud.callFunction({
        name: 'userLogin',
        data: {
          type: 'saveSession',
          sessionData: sessionData
        },
        success: res => {
          console.log('会话保存成功', res);
        },
        fail: err => {
          console.error('会话保存失败', err);
        }
      });
    },
    
    // 通知页面更新
    notifyPageUpdate: function() {
      const pages = getCurrentPages();
      if (pages.length > 0) {
        const currentPage = pages[pages.length - 1];
        if (currentPage && currentPage.updateMessageList) {
          currentPage.updateMessageList();
        }
      }
    }
  });