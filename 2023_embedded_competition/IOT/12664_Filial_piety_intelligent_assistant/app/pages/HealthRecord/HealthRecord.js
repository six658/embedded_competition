const tcp = getApp().globalData.socket;
Page({
    data: {
      InputBottom: 0,
      chatList: [], // 聊天消息列表
      cellList: [],
      inputValue: '', // 输入框的值
    },
    showDialog() {
        this.setData({
          showDialog: true,
          inputTitle: ''
        });
      },
      onTitleInput(event) {
        this.setData({
          inputTitle: event.detail.value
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
    onClickLeft() {
      wx.navigateBack();
    },
    inputChange(event){
        this.setData({
            inputValue:event.detail.value
        })
    },
    sendMessage() {
      tcp.write("music")
      const { inputValue, chatList } = this.data;
      if (inputValue.trim() === '') {
        return;
      }
      const newMessage = {
        content: inputValue,
        date: formatDate(new Date()),
        isSelf: true,
        avatar: 'https://ossweb-img.qq.com/images/lol/web201310/skin/big107000.jpg',
      };
      const updatedChatList = [...chatList, newMessage];
      this.setData({
        chatList: updatedChatList,
        inputValue: ''
      });
      wx.pageScrollTo({
        scrollTop: 99999,
        duration: 300
      });
      setTimeout(function () {
        tcp.write(new TextEncoder().encode(inputValue));
      }, 1000)
    },
    addMusic(){
        const { inputTitle } = this.data;
    if (!inputTitle) {
      return;
    }
    const newCell = { title: inputTitle };
    const updatedCellList = [...this.data.cellList, newCell];
    this.setData({
      cellList: updatedCellList,
      showDialog: false,
      inputTitle: ''
    });
  }
  });
  
  function formatDate(date) {
    const year = date.getFullYear();
    const month = formatNumber(date.getMonth() + 1);
    const day = formatNumber(date.getDate());
    const hours = formatNumber(date.getHours());
    const minutes = formatNumber(date.getMinutes());
    return `${year}-${month}-${day} ${hours}:${minutes}`;
  }
  
  function formatNumber(num) {
    return num < 10 ? `0${num}` : num;
  }
  