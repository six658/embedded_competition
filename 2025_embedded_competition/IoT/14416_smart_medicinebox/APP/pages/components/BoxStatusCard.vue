<template>
  <view class="status-card card">
    <text class="card-title">药箱状态</text>
    <view class="status-grid">
      <view class="status-item">
        <text class="status-label">当前温度</text>
        <view class="status-value-group">
          <text class="status-value">{{temperature.toFixed(1)}}°C</text>
          <text :class="['status-note', isTemperatureNormal ? 'normal' : 'warning']">
            {{isTemperatureNormal ? '适宜' : '偏高'}}
          </text>
        </view>
      </view>
      <view class="status-item">
        <text class="status-label">当前湿度</text>
        <view class="status-value-group">
          <text class="status-value">{{humidity.toFixed(1)}}%</text>
          <text :class="['status-note', isHumidityNormal ? 'normal' : 'warning']">
            {{isHumidityNormal ? '适宜' : '过高'}}
          </text>
        </view>
      </view>
      <view class="status-item">
        <text class="status-label">药箱状态</text>
        <view class="status-value-group">
          <text class="status-value">{{boxStatus ? '已打开' : '已关闭'}}</text>
          <text :class="['status-note', boxStatus ? 'opened' : 'closed']">
            {{boxStatus ? '当前开启' : '正常关闭'}}
          </text>
        </view>
      </view>
      <view class="status-item">
        <text class="status-label">综合环境</text>
        <view class="status-value-group">
          <text :class="['status-value', environmentStatusClass]">
            {{environmentStatusText}}
          </text>
          <text class="status-note">{{environmentStatusText === '环境正常' ? '适合储药' : '需调整'}}</text>
        </view>
      </view>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    temperature: Number,
    humidity: Number,
    boxStatus: Boolean,
    tempNormalRange: Array,
    humNormalRange: Array
  },
  computed: {
    isTemperatureNormal() {
      return this.temperature >= this.tempNormalRange[0] && 
             this.temperature <= this.tempNormalRange[1];
    },
    isHumidityNormal() {
      return this.humidity >= this.humNormalRange[0] && 
             this.humidity <= this.humNormalRange[1];
    },
    environmentStatusText() {
      return this.isTemperatureNormal && this.isHumidityNormal ? '环境正常' : '环境异常';
    },
    environmentStatusClass() {
      return this.isTemperatureNormal && this.isHumidityNormal ? 'status-normal' : 'status-warning';
    }
  }
}
</script>

<style scoped>
.status-card {
  .status-grid {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    gap: 24rpx;
    margin-top: 24rpx;
  }

  .status-item {
    background: #ffffff;
    padding: 32rpx 24rpx;
    border-radius: 16rpx;
    box-shadow: 0 4rpx 16rpx rgba(0, 0, 0, 0.06);
    transition: all 0.3s;

    &:hover {
      transform: translateY(-4rpx);
    }
  }

  .status-label {
    font-size: 28rpx;
    color: #909399;
    margin-bottom: 16rpx;
    letter-spacing: 0.5rpx;
  }

  .status-value-group {
    display: flex;
    align-items: center;
    justify-content: space-between;
  }

  .status-value {
    font-size: 40rpx;
    font-weight: 700;
    color: #303133;
  }

  .status-note {
    font-size: 24rpx;
    padding: 4rpx 12rpx;
    border-radius: 12rpx;
    white-space: nowrap;
  }

  .status-note.normal {
    background: rgba(#67C23A, 0.1);
    color: #67C23A;
  }

  .status-note.warning {
    background: rgba(#F56C6C, 0.1);
    color: #F56C6C;
  }

  .status-note.opened {
    background: rgba(#409EFF, 0.1);
    color: #409EFF;
  }

  .status-note.closed {
    background: rgba(#909399, 0.1);
    color: #909399;
  }

  .status-normal { 
    color: #67C23A;
    font-weight: 600;
  }
  
  .status-warning { 
    color: #F56C6C;
    font-weight: 600;
  }
}
</style>