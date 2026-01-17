Page({
  data: {
    theme: 'light',
    array: ['无', '侧平举', '站姿上举', '深蹲', '俯卧撑', '仰卧起坐', '臀桥', '开合跳', '高抬腿', '登山跑', '箭步跳', '波比跳', '马步蹲', '平板支撑', '侧平板支撑'],
    // 存储所有选择器的状态
    pickers: [{ 
      index: 0,   // 运动选择索引
      sliderValue: 50 // 滑块初始值
    }],
    // 存储最终选择结果
    selectedValues: []
  },

  // 运动选择器变化事件
  bindPickerChange(e) {
    const pickerIndex = parseInt(e.currentTarget.dataset.index);
    const selectedIndex = parseInt(e.detail.value);
    
    // 创建新数组，避免直接修改原数组
    const newPickers = [...this.data.pickers];
    
    // 更新当前选择器的值
    newPickers[pickerIndex].index = selectedIndex;
    
    // 如果选择了非"无"选项，且是最后一个选择器，则添加新选择器
    if (selectedIndex > 0 && pickerIndex === newPickers.length - 1) {
      newPickers.push({ 
        index: 0, 
        sliderValue: 50
      });
    }

    // 如果选择了"无"，且不是最后一个选择器，则移除后面的选择器
    else if (selectedIndex === 0 && pickerIndex < newPickers.length - 1) {
      newPickers.splice(pickerIndex + 1);
    }

    // === 修复：更新pickers数据 ===
    this.setData({
      pickers: newPickers
    });
    
    // 更新选择结果
    this.updateSelectedValues(newPickers);
  },
  
  // 滑块变化事件
  bindSliderChange(e) {
    const sliderIndex = parseInt(e.currentTarget.dataset.index);
    const sliderValue = parseInt(e.detail.value);
    
    const newPickers = [...this.data.pickers];
    newPickers[sliderIndex].sliderValue = sliderValue;
    
    this.setData({
      pickers: newPickers
    });
    
    // 更新选择结果
    this.updateSelectedValues(newPickers);
  },
  
  // 更新选择结果
  updateSelectedValues(pickers) {
    const selectedValues = pickers
      .map((picker, idx) => ({
        name: `运动${idx + 1}`,
        value: this.data.array[picker.index],
        sliderValue: picker.sliderValue
      }))
      .filter(item => item.value !== '无');
    
    this.setData({
      selectedValues: selectedValues
    });
  },

  // 跳转到下一个页面
  goToNextPage() {
    if (this.data.selectedValues.length === 0) {
      wx.showToast({
        title: '请至少选择一个运动',
        icon: 'none'
      });
      return;
    }
    
    // 将数据编码为JSON字符串
    const dataStr = encodeURIComponent(JSON.stringify(this.data.selectedValues));
    
    wx.navigateTo({
      url: `/packageExtend/pages/Start/Start?data=${dataStr}`
    });
  },
  
  onLoad() {
    this.setData({
      theme: wx.getSystemInfoSync().theme || 'light'
    });

    if (wx.onThemeChange) {
      wx.onThemeChange(({theme}) => {
        this.setData({theme})
      });
    }
    
    // 初始日志
    console.log('初始数据:', this.data);
  }
});
