<template>
	<view class="body" >
		<view class="userinfo">
			<view class="image">
				<image :src="avatarUrl"></image>
			</view>
			<view class="nickName">
				<text style="font-size: 25rpx; color: #5f5f5f; font-weight: 300;">用户名:</text>
				<text style="font-size: 25rpx; color: #353535; "></text>{{nickName}}<br />
				<text style="font-size: 18rpx;color:#5f5f5f ; font-weight: 300;">Guardian of the Wisdom Eye</text>
			</view>
		</view>
		  <view class="account">
			  <view class="view">
				  <text class="title">在线设备</text>
				  <text class="value">{{devices.length}}</text>
			  </view>
			  <view class="line"></view>
			  <view  class="view">
				  <text class="title">警报次数</text>
				  <text class="value">0</text>
			  </view>
			  <view class="line"></view>
			  <view  class="view">
			  <text class="title">通知</text>
			  <text class="value">1</text>
			  </view>
		  </view>
		  <!-- <view class="content-box" >
		  	<view>设备商城</view>
			<view>></view>
		  </view> -->
		  
		  
		  <view class="content-box" @click="editUserInfo()">
		  	 <view>编辑个人信息</view>
			 <view>></view>
		  </view>
		  <view class="content-box" @click="feedback()">
		  	<view>反馈问题</view>
			<view>></view>
		  </view>
		  <view class="content-box"  @click="signOut()">
		  	<view>退出登陆</view>
			<view>></view>
		  </view>
		 
		    
		  
		
	</view>
</template>

<script>
	const defaultAvatarUrl = 'https://mmbiz.qpic.cn/mmbiz/icTdbqWNOwNRna42FI242Lcia07jQodd2FJGIYQfG0LAJGFxM4FbnQP6yfMxBgJ0F3YRqJCJ1aPAK2dQagdusBZg/0'
	export default {
		data() {
			return {
				avatarUrl:"",
				nickName:''
			};
		},
		methods:{
			signOut(){
				uni.clearStorage();
				console.log("signOut")
				console.log(this.$store.state.devices.length)
				uni.reLaunch({
					url:"/pages/login/login"
				})
			},
			feedback(){
				uni.navigateTo({
					url:"/pages/feedback/feedback"
				})
			},
			editUserInfo(){
					uni.navigateTo({
						url:"/pages/editUserInfo/editUserInfo"
					})
			}
		},
		computed:{
			devices(){return this.$store.state.devices}
		
		},
		onLoad() {
			 this.avatarUrl=uni.getStorageSync("avatarUrl"),
			 this.nickName=uni.getStorageSync("nickName") ,
			 this.devices = this.$store.state.devices.length
		}
	}
</script>

<style lang="scss" scoped>
.body{
	background-color: #E8FFE8;
	width: 750rpx;
	height: 100vh;
	padding-top: 30rpx;
}

.account{
	height: 170rpx;
	margin-left: 85rpx;
	margin-right: 85rpx;
	margin-top: 30rpx;
	margin-bottom: 30rpx;
	display: flex;
	flex-direction: row;
	justify-content: center;
	align-items: center;
	background-color:#8FBF9F ;
	border-radius: 15px;
	.view{
		width: 33%;
		height: 100%;
		display: flex;
		flex-direction: column;
		justify-content: start;
		align-items:center;
		flex-wrap: wrap;
		.title{
			margin-top: 40rpx;
			font-size: 11px;
			font-weight: 300;
		}
		.value{
			color: #24613b;
			margin-top: 20rpx;
			font-size: 17px;
			font-weight: bold;
		}
	}
}

.line{
	width: 3rpx;
	height: 80%;
	background-color: #24613b;
}

.userinfo{
	display: flex;
	flex-direction: row;
	margin-left: 30rpx;
	.image{
		width: 70px;
		height: 70px;
		image{
			max-width: 100%;
			max-height: 100%;
		}
	}
	.nickName{
		margin-top: 10px;
		margin-left: 20px;
		color: #353535;
	}
}
.content-box {
	flex: 1;
	display: flex;
	flex-direction: row;
	justify-content: space-between;
	height: 100rpx;
	line-height: 44px;
	padding: 0 15px;
	position: relative;
	margin-top: 13rpx;
	background-color: #E8FFe2;
	border: 1px solid #f5f5f5;
}
</style>