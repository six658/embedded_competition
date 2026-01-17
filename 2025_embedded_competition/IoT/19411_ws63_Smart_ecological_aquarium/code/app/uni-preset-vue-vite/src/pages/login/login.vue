<template>
	<view class="container">
		<view class="header">
			<image class="logo" src="@/static/logo-icon.svg" mode="aspectFit"></image>
			<text class="title">智能生态缸</text>
			<view class="welcome-section">
				<text class="welcome-message">主人! 欢迎使用智能生态缸app</text>
				<text class="waving-hand">👋</text>
			</view>
		</view>

		<view class="form">
			<!-- 用户名输入 -->
			<view class="input-group">
				<image class="input-icon" src="@/static/user-icon.svg" mode="aspectFit"></image>
				<input class="input" type="text" placeholder="请输入用户名" v-model="username" />
			</view>

			<!-- 密码输入 -->
			<view class="input-group">
				<image class="input-icon" src="@/static/lock-icon.svg" mode="aspectFit"></image>
				<input class="input" :type="passwordFieldType" placeholder="请输入密码" v-model="password" />
				<image class="eye-icon" :src="passwordIcon" mode="aspectFit" @click="togglePasswordVisibility"></image>
			</view>

			<!-- 表单选项 -->
			<view class="form-options">
				<view class="remember-password">
					<checkbox :checked="rememberPassword" @click="toggleRememberPassword" color="#42B983" style="transform:scale(0.8)" />
					<text>记住密码</text>
				</view>
				<text class="forgot-password-link" @click="handleForgotPassword">忘记密码？</text>
			</view>

			<!-- 登录按钮 -->
			<button class="login-btn" @click="handleLogin" :disabled="isLoggingIn">
				<text v-if="!isLoggingIn">登录</text>
				<text v-else>登录中...</text>
			</button>

			<!-- 注册链接 -->
			<navigator url="/pages/register/register" class="register-link" hover-class="none">
				没有账号？<text class="highlight">立即注册</text>
			</navigator>
		</view>
	</view>
</template>

<script>
import { login } from '../../api/apiService';
import { saveUserInfo, saveRememberPassword, clearRememberPassword, getRememberPassword } from '../../utils/storage.js';

export default {
	data() {
		return {
			username: '',
			password: '',
			showPassword: false,
			rememberPassword: false,
			isLoggingIn: false
		}
	},
	computed: {
		passwordFieldType() {
			return this.showPassword ? 'text' : 'password';
		},
		passwordIcon() {
			return this.showPassword ? '/static/eye-open-icon.svg' : '/static/eye-closed-icon.svg';
		}
	},
	onLoad() {
		// 检查是否有记住的密码
		const remembered = getRememberPassword();
		if (remembered) {
			this.username = remembered.username;
			this.password = remembered.password;
			this.rememberPassword = true;
		}
	},
	methods: {
		togglePasswordVisibility() {
			this.showPassword = !this.showPassword;
		},
		toggleRememberPassword() {
			this.rememberPassword = !this.rememberPassword;
		},
		handleForgotPassword() {
			uni.showToast({
				title: '功能开发中',
				icon: 'none'
			});
		},
		async handleLogin() {
			if (!this.username || !this.password) {
				uni.showToast({ title: '请输入用户名和密码', icon: 'none' });
				return;
			}
			uni.showLoading({ title: '登录中...' });
			try {
				const response = await login(this.username, this.password);
				uni.hideLoading();

				// V2 Auth: 登录成功后，后端返回包含 token 和 userinfo 的 data 对象
				if (response.code === 0 && response.data && response.data.token) {
					// 使用 storage 工具类来保存用户信息和 token
					saveUserInfo({
						token: response.data.token,
						username: response.data.username,
						userId: response.data.userId
					});

					if (this.rememberPassword) {
						saveRememberPassword(this.username, this.password);
					} else {
						clearRememberPassword();
					}
					
					uni.reLaunch({ url: '/pages/config-wifi/config-wifi' });
				} else {
					// 处理业务逻辑错误，例如密码错误
					uni.showToast({ title: response.message || '登录失败', icon: 'none' });
				}
			} catch (error) {
				uni.hideLoading();
				uni.showToast({ title: error.message || '登录请求失败', icon: 'none' });
			}
		}
	}
}
</script>

<style lang="scss">
.container {
	min-height: 100vh;
	background-color: #fff;
	animation: fadeIn 0.8s ease-in-out;
}

@keyframes fadeIn {
	from { opacity: 0; }
	to { opacity: 1; }
}

.header {
	margin-top: 12vh;
	padding: 0 40rpx;
	display: flex;
	flex-direction: column;
	align-items: center;
	
	.logo {
		width: 160rpx;
		height: 160rpx;
		margin-bottom: 30rpx;
		animation: logo-bounce 1s ease-in-out;
	}

	@keyframes logo-bounce {
		0%, 100% { transform: translateY(0); }
		50% { transform: translateY(-10rpx); }
	}
	
	.title {
		font-size: 40rpx;
		color: #000;
		font-weight: 500;
	}

	.welcome-section {
		display: flex;
		align-items: center;
		margin-top: 15rpx;
	}

	.welcome-message {
		font-size: 28rpx;
		color: #888;
	}

	.waving-hand {
		font-size: 32rpx;
		margin-left: 10rpx;
		animation: wave-animation 2.5s infinite;
		transform-origin: 70% 70%;
	}

	@keyframes wave-animation {
		0% { transform: rotate(0.0deg) }
		10% { transform: rotate(14.0deg) }
		20% { transform: rotate(-8.0deg) }
		30% { transform: rotate(14.0deg) }
		40% { transform: rotate(-4.0deg) }
		50% { transform: rotate(10.0deg) }
		60% { transform: rotate(0.0deg) }
		100% { transform: rotate(0.0deg) }
	}
}

.form {
	margin-top: 80rpx;
	padding: 0 40rpx;
	
	.input-group {
		position: relative;
		display: flex;
		align-items: center;
		margin-bottom: 50rpx;
		border-bottom: 1rpx solid rgba(0, 0, 0, 0.1);
		padding-bottom: 20rpx;
		
		.input-icon {
			width: 40rpx;
			height: 40rpx;
			margin-right: 20rpx;
			opacity: 0.5;
		}
		
		.input {
			flex: 1;
			font-size: 32rpx;
			color: #333;
		}
		
		.eye-icon {
			width: 40rpx;
			height: 40rpx;
			padding: 10rpx;
		}
	}
	
	.form-options {
		display: flex;
		justify-content: space-between;
		align-items: center;
		margin-bottom: 40rpx;
		padding: 0 10rpx;
	}

	.remember-password {
		display: flex;
		align-items: center;
		
		text {
			font-size: 28rpx;
			color: #666;
		}
	}

	.forgot-password-link {
		font-size: 28rpx;
		color: #888;
	}
	
	.login-btn {
		width: 100%;
		height: 90rpx;
		line-height: 90rpx;
		text-align: center;
		background: #42B983;
		color: #fff;
		font-size: 32rpx;
		border-radius: 45rpx;
		margin: 60rpx 0 40rpx;
		transition: transform 0.1s ease;
		
		&:active {
			transform: scale(0.98);
		}

		&[disabled] {
			opacity: 0.7;
			background: #42B983;
		}
	}
	
	.register-link {
		text-align: center;
		font-size: 28rpx;
		color: #888;

		.highlight {
			color: #42B983;
			font-weight: 500;
		}
	}
}
</style> 