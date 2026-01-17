<template>
	<view>
		<view class="form">
			<view >
					<view class="title">设备名称</view>
					<input class="uni-input"  placeholder="设备名称" v-model="name"/>
			</view>
			<view >
					<view class="title">位置</view>
					<input class="uni-input" placeholder="设备位置" v-model="pos"/>
			</view>
			
			<view class="title">设备号:{{deviceId}}</view>
			<view class="title">视频源:{{video}}</view>
			<button style="margin-top: 100rpx;" @click='save' > 保存修改</button>
		</view>
	</view>
</template>

<script>
	const { baseUrl } = require('../../static/config.js');
	export default {
		data() {
			return {
				index:"",
				name:'',
				pos:'',
				deviceId:'',
				video:" "
			}
		},
		methods: {
		onLoad(option) {// 用上个页面传来的索引,查询并显示设备的原始信息
			console.log(option.deviceId)
			let devices = this.$store.state.devices
			let device  = devices.find(item=> item.deviceId == option.deviceId)
			this.name = device.name,
			this.pos = device.pos,
			this.video =device.video,
			this.deviceId = device.deviceId
		},
		async save(){
			let res = await this.doSave();
			await this.refresh()
			uni.redirectTo({url:"/pages/devices/devices"})
				
		},
		doSave(){
			let that = this
			let Token = uni.getStorageSync("token")
			uni.request({
				url: baseurl +"/updateDevice",
				data:{
					token:Token,
					name : that.name,
					pos : that.pos,
					deviceId:that.deviceId,
				},
			})
		}
		,
		refresh(){
			let that = this
				uni.getStorage({
					key:'token',
					success(res){
						uni.request({
							url: baseUrl +"/getDevices",
							data:{
								token:res.data,
							},
							success(res) {
								console.log("刷新缓存")
								that.$store.commit("refresh",res.data)
						}})
					}
				})
		}
		
		
	},
	}
</script>

<style lang="scss">
.form{
		background-color: rgb(248, 248, 248);
		height: 100vh;

		
		.title{
			padding-top: 55rpx;
			margin-left: 15rpx;
			font-size: 35rpx;
		}
		.uni-input{
			height: 70rpx;
			margin-top: 15rpx;
			padding-left: 15rpx;
			background-color: white;
		}
	}

</style>
