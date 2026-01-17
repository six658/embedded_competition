<template>
  <view v-if="visible" class="modal-mask">
    <view class="modal-container">
      <view class="modal-header">
        <text class="modal-title">删除确认</text>
      </view>
      <view class="modal-content">
        <text class="delete-confirm-text">确定要删除 {{ medicineName }} 吗？</text>
        <view class="btn-group">
          <view class="cancel-btn" @tap="$emit('cancel')">取消</view>
          <view class="confirm-btn" @tap="$emit('confirm')">确认删除</view>
        </view>
      </view>
    </view>
  </view>
</template>

<script>
export default {
  props: {
    visible: Boolean,
    medicineName: String
  }
}
</script>

<style scoped>
.modal-mask {
  position: fixed;
  z-index: 9998;
  top: 0;
  left: 0;
  width: 100%;
  height: 100%;
  background-color: rgba(0, 0, 0, 0.5);
  display: flex;
  justify-content: center;
  align-items: center;
}

.modal-container {
  width: 80%;
  background-color: #fff;
  border-radius: 20rpx;
  box-shadow: 0 4rpx 20rpx rgba(0, 0, 0, 0.1);
  position: relative;
}

.modal-header {
  padding: 30rpx;
  border-bottom: 1rpx solid #eee;
  text-align: center;
}

.modal-title {
  font-size: 36rpx;
  color: #333;
  font-weight: 500;
}

.modal-content {
  padding: 40rpx 30rpx;
}

.delete-confirm-text {
  font-size: 32rpx;
  color: #606266;
  text-align: center;
  margin-bottom: 40rpx;
}

.btn-group {
  display: flex;
  justify-content: space-around;
}

.cancel-btn, .confirm-btn {
  width: 280rpx;
  height: 88rpx;
  line-height: 88rpx;
  text-align: center;
  border-radius: 12rpx;
  font-size: 32rpx;
}

.cancel-btn {
  border: 1rpx solid #909399;
  color: #606266;
}

.confirm-btn {
  background-color: #F56C6C;
  color: white;
}
</style>