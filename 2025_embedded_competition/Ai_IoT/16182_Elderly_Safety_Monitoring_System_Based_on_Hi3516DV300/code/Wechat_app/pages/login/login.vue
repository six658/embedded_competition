<template>
	<view class="container">
		<view class="title">佑老安途</view>
		<view class="button">
			<u-button plain type="success" @click="getShouQuanPage">微信登录</u-button>
		</view>
		<view style="color: darkgray">登录既表示同意隐私权限</view>
		<u-popup :show="show" mode="bottom" mask-close-able="ture" @close="close">
			<view style="width: 750rpx;height: 300rpx;display: flex;flex-direction: column;align-items: center;">
				<view>登录</view>
				<u-line color="grey" />
				<view  style="margin-top: 30rpx;width: 500rpx;" >
					<u-button plain type="success" @click="showQuan" shape="square">一键登录</u-button>
				</view> 
				<view style="color: gray;margin-top: 10rpx;">将获取微信昵称和相关信息</view>
			</view>
		</u-popup>
	</view>
</template> 

<script>
	const { baseUrl } = require('../../static/config.js');
	export default {
		data() {
			return {
				userInfo:{},
				show:false
			};
		},
		methods:{
			login(){
				// wx.login()获取code
				wx.login({
					success:(res)=>{
						uni.request({
						    url: baseUrl+'/login', 
						    data: {
								code : res.code
						    },
						    success: (res) => {//获取到token
								if(res.data.code==200){
									console.log("老用户了")
									console.log(res.data.data) 
									uni.setStorageSync("token", res.data.data)//将token缓存到内存中//老用户
									uni.request({//获取用户的头像,设备等等信息
										url: baseUrl+"/getUserInfo", 
										data:{
											token:uni.getStorageSync("token"),
										},
										success(res) {
											console.log(res.data)
											if(res.data.code==200){
												uni.setStorageSync("avatarUrl",res.data.data.avatarUrl)
												uni.setStorageSync("nickName",res.data.data.nickName)
												uni.switchTab({
													url:"/pages/main/main"
												})
											}
											else{
												uni.showToast({
													title: '用户有问题',
													duration: 1000,
													icon: "error"
												})
											}
										}})
									 
								}else if(res.data.code==201){//新用户
									console.log("新用户")
									console.log(res.data.data)
									uni.setStorage({//将token缓存到内存中
										key: "token",
										data: res.data.data,
										success: function () {
											console.log('setStorage_success');
										},
									})
									uni.navigateTo({
										url:'/pages/newUserInfo/newUserInfo'
									})
								}else{
									console.log("wrong")
								}
								
						    }
						});
					}
				})
			},
			getShouQuanPage(){
				this.show=true
			},
			showQuan(){
				this.show=false
				this.login()
			},
			close(){
				this.show=false;
			}
	},
}
</script>

<style lang="scss" scoped>
	.container{
		width: 750rpx;
		height: 100vh;
		display: flex;
		flex-direction: column;
		align-items: center;
		.title{
			margin-top: 200rpx;
			font-size: 100rpx;
			color: cadetblue;
		}
	}
	.button{
		margin-top: 300rpx;
		width: 400rpx;
		height: 200rpx;
	}
</style>
