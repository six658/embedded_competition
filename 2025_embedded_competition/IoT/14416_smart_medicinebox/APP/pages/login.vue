<template>
  <view class="login-container">
    <!-- 背景装饰 -->
    <view class="bg-decoration top-left"></view>
    <view class="bg-decoration bottom-right"></view>
    
    <!-- 登录卡片 -->
    <view class="login-card">
      <view class="login-header">
        <image src="/static/logo.png" class="app-logo" mode="widthFix"></image>
        <text class="login-title">家庭健康管理系统</text>
        <text class="login-subtitle">请登录您的账号</text>
      </view>

      <view class="login-type">
        <button 
          :class="{ active: loginType === 'admin' }"
          @click="loginType = 'admin'"
        >
          <uni-icons type="manager" size="24" class="type-icon"></uni-icons>
          <text>管理员登录</text>
        </button>
        <button 
          :class="{ active: loginType === 'member' }"
          @click="loginType = 'member'"
        >
          <uni-icons type="people" size="24" class="type-icon"></uni-icons>
          <text>成员登录</text>
        </button>
      </view>

      <view class="login-form">
        <!-- 管理员登录表单 -->
        <view v-if="loginType === 'admin'" class="form-group">
          <view class="input-wrapper">
            <uni-icons type="phone" size="28" class="input-icon"></uni-icons>
            <input 
              v-model="adminAccount" 
              type="text" 
              placeholder="管理员手机号"
              class="input-field"
              maxlength="11"
            />
          </view>
          
          <view class="input-wrapper">
            <uni-icons type="lock" size="28" class="input-icon"></uni-icons>
            <input 
              v-model="adminPassword" 
              type="password" 
              placeholder="密码"
              class="input-field"
            />
          </view>
          
          <view class="remember-me">
            <label class="remember-label">
              <checkbox 
                :checked="rememberMe" 
                @click.stop="rememberMe = !rememberMe" 
                class="custom-checkbox"
              />
              <text>记住我</text>
              <view class="toggle-track" :class="{ checked: rememberMe }">
                <view class="toggle-thumb"></view>
              </view>
            </label>
          </view>
          
          <text v-if="errorMsg" class="error-tip">{{ errorMsg }}</text>
        </view>

        <!-- 成员登录表单 -->
        <view v-else class="form-group">
          <view class="input-wrapper invite-code">
            <uni-icons type="code" size="28" class="input-icon"></uni-icons>
            <input 
              v-model="inviteCode" 
              type="number" 
              placeholder="6位邀请码"
              class="input-field"
              @input="handleInviteCodeInput"
              maxlength="6"
            />
            <text class="code-length">{{ inviteCode.length }}/6</text>
          </view>
          
          <text v-if="errorMsg" class="error-tip">{{ errorMsg }}</text>
        </view>

        <button 
          @click="handleLogin" 
          class="login-btn"
          :loading="isLoading"
        >
          <text>登录</text>
        </button>
        
        <!-- 辅助链接 -->
        <view v-if="loginType === 'admin'" class="helper-links">
          <text @click="forgetPassword" class="link-text">忘记密码?</text>
          <text @click="registerAdmin" class="link-text">注册账号</text>
        </view>
      </view>
    </view>

    <!-- 开发调试按钮 -->
    <view v-if="isDevTool" class="debug-btn">
      <button @click="clearStorage" class="debug-button">清除本地缓存</button>
      <button v-if="hasLoginInfo" @click="logout" class="debug-button">退出登录</button>
    </view>
  </view>
</template>

<script>
export default {
  data() {
    return {
      loginType: 'admin',
      adminAccount: '',
      adminPassword: '',
      inviteCode: '',
      errorMsg: '',
      rememberMe: true,
      isLoggedIn: false,
      isLoading: false // 登录加载状态
    };
  },
  computed: {
    isDevTool() {
      try {
        const systemInfo = uni.getSystemInfoSync();
        return systemInfo.platform === 'devtools';
      } catch (e) {
        return false;
      }
    },
    hasLoginInfo() {
      const savedLogin = uni.getStorageSync('savedLogin');
      return savedLogin && savedLogin.account && savedLogin.password;
    }
  },
  onLoad() {
    const userInfo = uni.getStorageSync('userInfo');
    this.isLoggedIn = !!userInfo;
    
    if (this.isLoggedIn) {
      setTimeout(() => {
        uni.switchTab({ url: '/pages/user/user' });
      }, 300);
    }
  },
  onShow() {
    if (!this.isLoggedIn) {
      this.checkLoginStatus();
    }
  },
  methods: {
    checkLoginStatus() {
      const savedLogin = uni.getStorageSync('savedLogin');
      if (savedLogin && savedLogin.account && savedLogin.password) {
        this.adminAccount = savedLogin.account;
        this.adminPassword = savedLogin.password;
      }
    },

    handleInviteCodeInput(e) {
      this.inviteCode = e.target.value.replace(/\D/g, '').slice(0, 6);
    },

    async handleLogin() {
      this.errorMsg = '';
      this.isLoading = true;
      
      try {
        if (this.loginType === 'admin') {
          // 管理员登录验证
          if (!/^\d{11}$/.test(this.adminAccount)) {
            this.errorMsg = '请输入11位手机号';
            return;
          }
          if (!this.adminPassword) {
            this.errorMsg = '请输入密码';
            return;
          }
          
          // 模拟登录请求延迟
          await new Promise(resolve => setTimeout(resolve, 800));
          
          // 实际项目中替换为真实接口验证
          if (this.adminPassword !== this.adminAccount) {
            this.errorMsg = '密码错误';
            return;
          }
          
          // 保存登录信息
          if (this.rememberMe) {
            uni.setStorageSync('savedLogin', {
              account: this.adminAccount,
              password: this.adminPassword
            });
          } else {
            uni.removeStorageSync('savedLogin');
          }
          
          uni.setStorageSync('userInfo', { type: 'admin', account: this.adminAccount });
          
        } else {
          // 成员登录验证
          if (!/^\d{6}$/.test(this.inviteCode)) {
            this.errorMsg = '请输入6位数字邀请码';
            return;
          }
          
          // 模拟登录请求延迟
          await new Promise(resolve => setTimeout(resolve, 800));
          
          const familyUsers = uni.getStorageSync('localUsers') || [];
          const validCodes = familyUsers.map(user => user.invitationCode);
          
          if (!validCodes.includes(this.inviteCode)) {
            this.errorMsg = '邀请码错误或已失效';
            return;
          }
          
          const userInfo = familyUsers.find(user => user.invitationCode === this.inviteCode);
          uni.setStorageSync('userInfo', { 
            type: 'member', 
            code: this.inviteCode,
            userName: userInfo.name
          });
        }

        // 登录成功处理
        this.isLoggedIn = true;
        uni.showToast({ title: '登录成功', icon: 'success' });
        
        setTimeout(() => {
          uni.switchTab({ url: '/pages/user/user' });
        }, 1000);

      } catch (e) {
        this.errorMsg = '登录失败，请重试';
        console.error('登录错误:', e);
      } finally {
        this.isLoading = false;
      }
    },
    
    logout() {
      try {
        uni.removeStorageSync('userInfo');
        uni.removeStorageSync('savedLogin');
        this.adminAccount = '';
        this.adminPassword = '';
        this.inviteCode = '';
        this.isLoggedIn = false;
        uni.showToast({ title: '已退出登录', icon: 'success' });
      } catch (e) {
        uni.showToast({ title: '退出失败', icon: 'none' });
      }
    },

    clearStorage() {
      try {
        uni.clearStorageSync();
        this.adminAccount = '';
        this.adminPassword = '';
        this.inviteCode = '';
        this.isLoggedIn = false;
        uni.showToast({ title: '缓存已清除', icon: 'success' });
      } catch (e) {
        uni.showToast({ title: '清除失败', icon: 'none' });
      }
    },
    
    // 新增辅助功能
    forgetPassword() {
      uni.showModal({
        title: '忘记密码',
        content: '请联系系统管理员重置密码',
        showCancel: false
      });
    },
    
    registerAdmin() {
      uni.navigateTo({ url: '/pages/register/register' });
    }
  }
};
</script>

<style scoped>
/* 基础样式 */
.login-container {
  position: relative;
  min-height: 100vh;
  padding: 20rpx;
  background-color: #f5f7fa;
  display: flex;
  flex-direction: column;
  align-items: center;
  justify-content: center;
  overflow: hidden;
}

/* 背景装饰 */
.bg-decoration {
  position: absolute;
  width: 400rpx;
  height: 400rpx;
  border-radius: 50%;
  background: rgba(0, 122, 255, 0.05);
  z-index: 1;
}

.top-left {
  top: -150rpx;
  left: -150rpx;
}

.bottom-right {
  bottom: -150rpx;
  right: -150rpx;
}

/* 登录卡片 */
.login-card {
  width: 100%;
  max-width: 560rpx;
  padding: 60rpx 40rpx;
  background-color: #ffffff;
  border-radius: 32rpx;
  box-shadow: 0 10rpx 40rpx rgba(0, 0, 0, 0.08);
  position: relative;
  z-index: 2;
}

/* 头部样式 */
.login-header {
  text-align: center;
  margin-bottom: 60rpx;
}

.app-logo {
  width: 160rpx;
  height: 160rpx;
  margin-bottom: 30rpx;
  border-radius: 50%;
  box-shadow: 0 4rpx 16rpx rgba(0, 122, 255, 0.15);
  padding: 10rpx;
  background-color: #f5f7fa;
}

.login-title {
  font-size: 40rpx;
  font-weight: 700;
  color: #1d2129;
  margin-bottom: 10rpx;
  display: block;
}

.login-subtitle {
  font-size: 26rpx;
  color: #86909c;
}

/* 登录类型切换 */
.login-type {
  display: flex;
  margin-bottom: 50rpx;
  border-radius: 16rpx;
  overflow: hidden;
  border: 1px solid #e5e6eb;
}

.login-type button {
  flex: 1;
  height: 90rpx;
  line-height: 90rpx;
  font-size: 28rpx;
  background-color: #ffffff;
  color: #4e5969;
  border: none;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: all 0.3s ease;
}

.login-type button.active {
  background-color: #007aff;
  color: #ffffff;
}

.type-icon {
  margin-right: 10rpx;
}

/* 表单样式 */
.login-form {
  margin-bottom: 20rpx;
}

.form-group {
  margin-bottom: 30rpx;
}

.input-wrapper {
  position: relative;
  margin-bottom: 28rpx;
}

.input-field {
  width: 100%;
  height: 96rpx;
  padding: 0 30rpx 0 80rpx;
  border: 1px solid #e5e6eb;
  border-radius: 16rpx;
  font-size: 30rpx;
  color: #1d2129;
  box-sizing: border-box;
  transition: border-color 0.3s ease;
}

.input-field:focus {
  border-color: #007aff;
  outline: none;
  box-shadow: 0 0 0 3rpx rgba(0, 122, 255, 0.1);
}

.input-field::placeholder {
  color: #c9cdD4;
}

.input-icon {
  position: absolute;
  left: 30rpx;
  top: 50%;
  transform: translateY(-50%);
  color: #86909c;
}

/* 邀请码特殊样式 */
.invite-code {
  position: relative;
}

.code-length {
  position: absolute;
  right: 30rpx;
  top: 50%;
  transform: translateY(-50%);
  font-size: 26rpx;
  color: #86909c;
}

/* 记住我样式 */
.remember-me {
  display: flex;
  align-items: center;
  margin: 10rpx 0 30rpx;
}

.remember-label {
  display: flex;
  align-items: center;
  font-size: 28rpx;
  color: #4e5969;
}

/* 自定义复选框 */
.custom-checkbox {
  width: 0;
  height: 0;
  opacity: 0;
  margin: 0;
}

.toggle-track {
  width: 56rpx;
  height: 32rpx;
  background-color: #e5e6eb;
  border-radius: 16rpx;
  margin-right: 12rpx;
  position: relative;
  transition: background-color 0.3s ease;
}

.toggle-track.checked {
  background-color: #007aff;
}

.toggle-thumb {
  width: 28rpx;
  height: 28rpx;
  border-radius: 50%;
  background-color: #ffffff;
  position: absolute;
  top: 2rpx;
  left: 2rpx;
  transition: transform 0.3s ease;
  box-shadow: 0 2rpx 5rpx rgba(0, 0, 0, 0.1);
}

.toggle-track.checked .toggle-thumb {
  transform: translateX(24rpx);
}

/* 错误提示 */
.error-tip {
  display: block;
  color: #ff4d4f;
  font-size: 26rpx;
  text-align: center;
  margin: 10rpx 0 20rpx;
  min-height: 30rpx;
}

/* 登录按钮 */
.login-btn {
  width: 100%;
  height: 96rpx;
  line-height: 96rpx;
  background-color: #007aff;
  border-radius: 16rpx;
  color: #ffffff;
  font-size: 32rpx;
  font-weight: 500;
  border: none;
  display: flex;
  align-items: center;
  justify-content: center;
  transition: background-color 0.3s ease;
  margin-bottom: 30rpx;
}

.login-btn:hover {
  background-color: #0066d0;
}

.login-btn:active {
  background-color: #0052aa;
}

.login-btn[loading] {
  background-color: #66b1ff;
}

/* 辅助链接 */
.helper-links {
  display: flex;
  justify-content: space-between;
  margin-top: 20rpx;
}

.link-text {
  font-size: 26rpx;
  color: #007aff;
  cursor: pointer;
  padding: 10rpx 0;
  position: relative;
}

.link-text::after {
  content: '';
  position: absolute;
  bottom: 0;
  left: 0;
  width: 0;
  height: 1rpx;
  background-color: #007aff;
  transition: width 0.3s ease;
}

.link-text:hover::after {
  width: 100%;
}

/* 调试按钮 */
.debug-btn {
  position: fixed;
  bottom: 30rpx;
  left: 0;
  right: 0;
  display: flex;
  justify-content: center;
  gap: 20rpx;
  z-index: 10;
}

.debug-button {
  color: #ff4d4f;
  border: 1px solid #ff4d4f;
  background-color: transparent;
  height: 70rpx;
  font-size: 26rpx;
  padding: 0 20rpx;
  border-radius: 10rpx;
}
</style>