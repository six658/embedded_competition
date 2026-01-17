<template>
	<view class="container">
		<view class="nav-bar">
			<navigator url="/pages/login/login" open-type="navigateBack" hover-class="none">
				<text class="back-icon">〈</text>
			</navigator>
			<text class="title">注册</text>
		</view>
		
		<view class="form">
			<view class="input-group">
				<image class="input-icon" src="@/static/user-icon.svg" mode="aspectFit"></image>
				<input class="input" type="text" v-model="username" placeholder="请输入用户名" />
			</view>
			
			<view class="input-group">
				<image class="input-icon" src="@/static/lock-icon.svg" mode="aspectFit"></image>
				<input class="input" :type="showPassword ? 'text' : 'password'" v-model="password" placeholder="请输入密码" />
				<image class="eye-icon" :src="showPassword ? '@/static/eye-open-icon.svg' : '@/static/eye-closed-icon.svg'" mode="aspectFit" @click="togglePasswordVisibility"></image>
			</view>
			
			<view class="input-group">
				<image class="input-icon" src="@/static/lock-icon.svg" mode="aspectFit"></image>
				<input class="input" :type="showConfirmPassword ? 'text' : 'password'" v-model="confirmPassword" placeholder="请确认密码" />
				<image class="eye-icon" :src="showConfirmPassword ? '@/static/eye-open-icon.svg' : '@/static/eye-closed-icon.svg'" mode="aspectFit" @click="toggleConfirmPasswordVisibility"></image>
			</view>
			
			<button class="register-btn" @click="handleRegister" :disabled="isLoading">
				<text v-if="!isLoading">注册</text>
				<text v-else>注册中...</text>
			</button>
			
			<navigator url="/pages/login/login" class="login-link" open-type="navigateBack" hover-class="none">
				已有账号？立即登录
			</navigator>
		</view>
	</view>
</template>

<script>
import { register } from '@/api/apiService';

export default {
	data() {
		return {
			username: '',
			password: '',
			confirmPassword: '',
			showPassword: false,
			showConfirmPassword: false,
			isLoading: false
		}
	},
	methods: {
		togglePasswordVisibility() {
			this.showPassword = !this.showPassword
		},
		toggleConfirmPasswordVisibility() {
			this.showConfirmPassword = !this.showConfirmPassword
		},
		async handleRegister() {
			if (!this.username.trim() || !this.password || !this.confirmPassword) {
				uni.showToast({
					title: '请填写完整信息',
					icon: 'none'
				});
				return;
			}
			
			if (this.password !== this.confirmPassword) {
				uni.showToast({
					title: '两次输入的密码不一致',
					icon: 'none'
				});
				return;
			}
			
			this.isLoading = true;
			try {
				await register(this.username.trim(), this.password);

				uni.showToast({
					title: '注册成功',
					icon: 'success'
				});

				setTimeout(() => {
					uni.navigateBack();
				}, 1500);

			} catch(error) {
				uni.showToast({
					title: error.message || '注册失败，请重试',
					icon: 'none'
				});
			} finally {
				this.isLoading = false;
			}
		}
	}
}
</script>

<style lang="scss">
.container {
	min-height: 100vh;
	background-color: #fff;
}

.nav-bar {
	position: relative;
	height: 88rpx;
	display: flex;
	align-items: center;
	justify-content: center;
	background: #fff;
	border-bottom: 1rpx solid rgba(0, 0, 0, 0.1);
	
	.back-icon {
		position: absolute;
		left: 30rpx;
		font-size: 36rpx;
		color: #000;
	}
	
	.title {
		font-size: 34rpx;
		color: #000;
		font-weight: 500;
	}
}

.form {
	padding: 60rpx 40rpx;
	
	.input-group {
		position: relative;
		display: flex;
		align-items: center;
		margin-bottom: 40rpx;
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
	
	.register-btn {
		width: 100%;
		height: 90rpx;
		line-height: 90rpx;
		text-align: center;
		background: #fff;
		color: #000;
		font-size: 32rpx;
		border-radius: 45rpx;
		margin: 60rpx 0 40rpx;
		border: 2rpx solid #000;

		&[disabled] {
			opacity: 0.7;
			background-color: #f2f2f2;
		}
	}
	
	.login-link {
		text-align: center;
		font-size: 28rpx;
		color: #42B983;
	}
}
</style> 