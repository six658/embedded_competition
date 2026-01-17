<template>
  <scroll-view scroll-y="true" class="scroll-container">
    <!-- 顶部标题栏 -->
    <view class="header">
      <text class="title">家庭用户管理</text>
      <text class="sub-title">最多可添加5位家庭成员</text>
    </view>

    <!-- 用户列表 -->
    <view class="user-grid">
      <view 
        v-for="(user, index) in boundUsers" 
        :key="user.id" 
        class="user-card"
      >
        <view class="card-cover">
          <image 
            :src="user.avatarUrl || defaultAvatar" 
            class="avatar" 
            mode="aspectFill"
          />
          <view class="status-dot" :style="{ backgroundColor: user.isDefault ? '#007aff' : '#ddd' }"></view>
        </view>
        <view class="card-content">
          <text class="user-name">{{ user.name }}</text>
          <text class="user-id">ID: {{ user.id.slice(-4) }}</text>
          <text class="invitation-code" v-if="user.invitationCode">邀请码: {{ user.invitationCode }}</text>
        </view>
      </view>
    </view>

    <!-- 添加用户按钮 -->
    <view 
      v-if="boundUsers.length < 5" 
      class="add-user-container"
      @click="showAddUserModal = true"
    >
      <view class="add-user-fab">
        <uni-icons type="add" size="36" color="#fff" />
      </view>
      <text class="add-user-text">添加用户</text>
    </view>

    <!-- 添加用户面板 -->
    <view v-if="showAddUserModal" class="add-user-panel">
      <view class="panel-header">
        <text class="panel-title">新增家庭成员</text>
        <button @click="showAddUserModal = false" class="close-btn">
          <uni-icons type="close" size="24" color="#666" />
        </button>
      </view>
      <view class="panel-form">
        <input 
          v-model="newUserName" 
          placeholder="请输入姓名（如：爸爸/妈妈）" 
          class="input-field"
          :class="{ 'has-error': !newUserName && showError }"
        />
        <view v-if="!newUserName && showError" class="error-tip">请填写姓名</view>
      </view>
      <button 
        @click="addUser" 
        class="panel-confirm-btn"
        :disabled="!newUserName || boundUsers.length >= 5"
      >
        确认添加
      </button>
    </view>

    <!-- 空状态提示 -->
    <view v-if="boundUsers.length === 0" class="empty-state">
      <uni-icons type="people" size="120" color="#e5e5e5" />
      <text class="empty-text">点击右下角“+”添加用户</text>
    </view>

    <!-- 退出登录按钮（所有用户可见） -->
    <view class="logout-container">
      <button @click="handleLogout" class="logout-btn">退出登录</button>
    </view>
  </scroll-view>
</template>

<script>
export default {
  data() {
    return {
      // 用户管理相关状态
      boundUsers: [], 
      defaultAvatar: 'https://picsum.photos/200/200?random=1', 
      showAddUserModal: false, 
      newUserName: '', 
      showError: false, 
      userType: '' 
    };
  },
  onShow() {
    const userInfo = uni.getStorageSync('userInfo');
    if (!userInfo) {
      uni.navigateTo({ url: '/pages/login/login' });
      return;
    }
    this.userType = userInfo.type;
    this.loadBoundUsers();
  },
  created() {
    const userInfo = uni.getStorageSync('userInfo');
    if (!userInfo) {
      uni.navigateTo({ url: '/pages/login/login' });
      return;
    }
  },
  methods: {
    // ========== 原有用户管理方法 ==========
    loadBoundUsers() {
      this.boundUsers = uni.getStorageSync('localUsers') || [];
    },

    saveBoundUsers() {
      uni.setStorageSync('localUsers', this.boundUsers);
      this.showToast('操作已保存');
    },

    generateInvitationCode() {
      return Math.floor(100000 + Math.random() * 900000).toString();
    },

    addUser() {
      if (!this.newUserName.trim()) {
        this.showError = true; 
        return;
      }
      
      const newUser = {
        id: Date.now().toString(), 
        name: this.newUserName.trim(), 
        avatarUrl: `https://picsum.photos/200/200?random=${Math.random()}`, 
        isDefault: this.boundUsers.length === 0,
        invitationCode: this.generateInvitationCode()
      };
      
      this.boundUsers.push(newUser); 
      this.saveBoundUsers(); 
      this.resetModal(); 
    },

    setDefaultUser(id) {
      this.boundUsers = this.boundUsers.map(user => ({
        ...user,
        isDefault: user.id === id 
      }));
      this.saveBoundUsers(); 
    },

    resetModal() {
      this.newUserName = '';
      this.showAddUserModal = false;
      this.showError = false;
    },

    showToast(msg) {
      uni.showToast({ title: msg, duration: 1500, icon: 'none' });
    },

    handleLogout() {
      // 清除用户信息
      uni.removeStorageSync('userInfo');
      
      // 如果是管理员登录，也清除保存的登录信息
      if (this.userType === 'admin') {
        uni.removeStorageSync('savedLogin');
      }
      
      // 跳转到登录页
      uni.navigateTo({ url: '/pages/login/login' });
    }
  }
};
</script>

<style scoped>
/* 样式保持不变 */
.scroll-container {
  height: 100vh;
  padding: 30rpx;
}

.header {
  margin-bottom: 40rpx;
}

.title {
  font-size: 36rpx;
  font-weight: bold;
  color: #333;
}

.sub-title {
  margin-top: 12rpx;
  font-size: 28rpx;
  color: #666;
}

.user-grid {
  display: flex;
  flex-direction: column;
  gap: 24rpx;
}

.user-card {
  padding: 24rpx;
  border-radius: 16rpx;
  background: #fff;
  box-shadow: 0 4rpx 12rpx rgba(0,0,0,0.08);
  display: flex;
  align-items: center;
  transition: all 0.3s;
}

.card-cover {
  position: relative;
  margin-right: 24rpx;
}

.avatar {
  width: 80rpx;
  height: 80rpx;
  border-radius: 50%;
  object-fit: cover;
}

.status-dot {
  position: absolute;
  bottom: 0;
  right: 0;
  width: 16rpx;
  height: 16rpx;
  border-radius: 50%;
  border: 2rpx solid #fff;
}

.card-content {
  flex: 1;
}

.user-name {
  font-size: 28rpx;
  font-weight: 600;
  color: #333;
}

.user-id {
  margin-top: 4rpx;
  font-size: 22rpx;
  color: #999;
}

.invitation-code {
  margin-top: 4rpx;
  font-size: 24rpx;
  color: #007aff;
  font-weight: 500;
}

.add-user-container {
  margin-top: 40rpx;
  display: flex;
  flex-direction: column;
  align-items: center;
  cursor: pointer;
}

.add-user-fab {
  width: 80rpx;
  height: 80rpx;
  border-radius: 50%;
  background: #007aff;
  display: flex;
  align-items: center;
  justify-content: center;
  box-shadow: 0 4rpx 12rpx rgba(0,122,255,0.3);
}

.add-user-text {
  margin-top: 12rpx;
  font-size: 28rpx;
  color: #007aff;
}

.add-user-panel {
  position: fixed;
  top: 50%;
  left: 50%;
  transform: translate(-50%, -50%);
  width: 680rpx;
  background: #fff;
  border-radius: 24rpx;
  padding: 40rpx;
  z-index: 1000;
}

.panel-header {
  display: flex;
  justify-content: space-between;
  align-items: center;
  margin-bottom: 32rpx;
}

.panel-title {
  font-size: 32rpx;
  font-weight: 600;
  color: #333;
}

.close-btn {
  padding: 8rpx;
}

.input-field {
  height: 80rpx;
  padding: 0 24rpx;
  border: 2rpx solid #e5e5e5;
  border-radius: 12rpx;
  font-size: 28rpx;
}

.input-field.has-error {
  border-color: #ff4d4f;
}

.error-tip {
  margin-top: 8rpx;
  font-size: 24rpx;
  color: #ff4d4f;
}

.panel-confirm-btn {
  margin-top: 40rpx;
  height: 80rpx;
  background: #007aff;
  color: #fff;
  border-radius: 12rpx;
  font-size: 28rpx;
}

.empty-state {
  display: flex;
  flex-direction: column;
  align-items: center;
  margin-top: 100rpx;
}

.empty-text {
  margin-top: 24rpx;
  font-size: 28rpx;
  color: #999;
}

.logout-container {
  margin-top: 60rpx;
  padding: 0 30rpx;
}

.logout-btn {
  height: 80rpx;
  background: #f5f5f5;
  color: #333;
  border-radius: 12rpx;
  font-size: 28rpx;
}
</style>