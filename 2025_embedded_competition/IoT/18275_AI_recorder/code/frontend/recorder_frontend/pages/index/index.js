const { BASE_URL, API_ENDPOINTS } = require('../../config');

Page({
  data: {
    records: [],
    socket: null,
    showRenameModal: false,
    renameInput: '',
    renameId: null
  },

  onLoad() {
    // 页面加载时获取录音列表
    this.getRecordings();
    this.initWebSocket();
  },

  getRecordings() {
    wx.showLoading({
      title: '加载中...'
    });

    wx.request({
      url: API_ENDPOINTS.RECORDINGS.LIST,
      method: 'GET',
      success: (res) => {
        if (res.statusCode === 200 && res.data.recordings) {
          this.setData({
            records: res.data.recordings
          });
        } else {
          wx.showToast({
            title: '获取录音列表失败',
            icon: 'error'
          });
        }
      },
      fail: (err) => {
        console.error('获取录音列表失败:', err);
        wx.showToast({
          title: '获取录音列表失败',
          icon: 'error'
        });
      },
      complete: () => {
        wx.hideLoading();
      }
    });
  },

  goDetail(e) {
    const id = e.currentTarget.dataset.id;
    const record = this.data.records.find(item => item.id == id);
    if (!record) {
      wx.showToast({ title: '录音ID不存在', icon: 'none' });
      return;
    }

    // 拼接完整的音频url
    // 注意：file_path 里的 \ 要替换成 /，否则URL不对
    const filePath = record.file_path.replace(/\\/g, '/');
    record.url = `${BASE_URL}/media/${filePath}`;

    const recordStr = encodeURIComponent(JSON.stringify(record));
    wx.navigateTo({
      url: `/pages/details/details?record=${recordStr}`,
      success: () => {
        console.log('跳转前record:', record);
        console.log('页面跳转成功');
      },
      fail: (err) => {
        console.error('页面跳转失败:', err);
        wx.showToast({
          title: '页面跳转失败',
          icon: 'none'
        });
      }
    });
  },
  deleteRecord(e) {
    const id = e.currentTarget.dataset.id;
    wx.showModal({
      title: '提示',
      content: '确定要删除该录音吗？',
      success: (res) => {
        if (res.confirm) {
          wx.request({
            url: API_ENDPOINTS.RECORDINGS.DELETE(id),
            method: 'POST',
            data: {
              record_id: id
            },
            success: (res) => {
               if (res.data && res.data.status === "success") {
                const newRecords = this.data.records.filter(item => item.id != id);
                this.setData({ records: newRecords });
                wx.showToast({
                  title: '删除成功',
                  icon: 'success'
                });
              } else {
                wx.showToast({
                  title: '删除失败',
                  icon: 'error'
                });
              }
            },
            fail: (err) => {
              console.error('删除请求失败:', err);
              wx.showToast({
                title: '删除失败',
                icon: 'error'
              });
            }
          });
        }
      }
    });
  },
      renameRecord(e) {
        const id = e.currentTarget.dataset.id;
        const oldName = e.currentTarget.dataset.name;
        
        wx.showModal({
          title: '重命名',
          editable: true,
          placeholderText: oldName,
          content: '',
          success: (res) => {
            // 兼容不同小程序版本
            const newName = res.content || res.inputValue;
            if (res.confirm && newName) {
              wx.request({
                url: API_ENDPOINTS.RECORDINGS.RENAME(id),
                method: 'POST',
                data: {
                  record_id: id,
                  new_name: newName
                },
                success: (res2) => {
                  if (res2.data && res2.data.status === "success") {
                    const newRecords = this.data.records.map(item => {
                      if (item.id == id) {
                        return { ...item, name: newName };
                      }
                      return item;
                    });
                    this.setData({ records: newRecords });
                    wx.showToast({
                      title: '重命名成功',
                      icon: 'success'
                    });
                  } else {
                    wx.showToast({
                      title: '重命名失败',
                      icon: 'error'
                    });
                  }
                },
                fail: (err) => {
                  console.error('重命名请求失败:', err);
                  wx.showToast({
                    title: '重命名失败',
                    icon: 'error'
                  });
                }
              });
            }
          }
    });
  },
  initWebSocket() {
    const that = this;
    const socket = wx.connectSocket({
      url: 'ws://10.151.21.52:9999/ws/recordings/', // 替换为你的 WebSocket 地址
      success: () => console.log('WebSocket 连接建立成功')
    });

    socket.onOpen(() => {
      console.log('WebSocket 已打开');
    });

    socket.onMessage((res) => {
      const msg = JSON.parse(res.data);
      if (msg.type === 'file_changed') {
        console.log('检测到文件变化，正在刷新录音列表...');
        that.getRecordings();
      }
    });

    socket.onError((err) => {
      console.error('WebSocket 连接错误', err);
    });

    socket.onClose(() => {
      console.log('WebSocket 已关闭');
      //  可选自动重连
      setTimeout(() => { that.initWebSocket(); }, 3000);
    });

    this.setData({ socket });
  },
  openRenameModal(e) {
    const { id, name } = e.currentTarget.dataset;
    this.setData({
      showRenameModal: true,
      renameInput: name,
      renameId: id
    });
  },
  onRenameInput(e) {
    this.setData({ renameInput: e.detail.value });
  },
  cancelRename() {
    this.setData({ showRenameModal: false, renameInput: '', renameId: null });
  },
  confirmRename() {
    const { renameInput, renameId } = this.data;
    // 这里发请求重命名
    // ...
    this.setData({ showRenameModal: false, renameInput: '', renameId: null });
  }
})