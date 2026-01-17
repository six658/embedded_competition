<template>
	<view>
		<u-empty text="无设备" mode="list" v-if="list2.length==0"></u-empty>
		<uni-swipe-action v-else>
			<uni-swipe-action-item
			    :right-options="options"
				v-for="(item,index) in list2" :key="item.deviceId"
				@click="contentClick($event,index)"
			>
				<view class="content-box" >
					<text class="content-text">{{index}}:&nbsp;{{item.name}}</text>
				</view>
			</uni-swipe-action-item>
		</uni-swipe-action>
		<view> 
			<button type="success" @click="addDevice">添加设备</button>
		</view>
	</view>
</template>
 
<script>
const { baseUrl } = require('../../static/config.js');
export default {
	data() {
		return {
			options: [
				{
					text: '删除',
					style: {
						backgroundColor: '#dd524d'
					}
				},
				{
					text: '详情',
					style: {
						backgroundColor: '#00aaff'
					}
				}
			],
			timer: null
		};
	},
	computed:{
		list2(){
			return	this.$store.state.devices
		}
	},
	methods: {
		contentClick(e,index) {
			if(e.index==1){//点击了详情页
				let that = this
				uni.redirectTo({
				  url: `/pages/DeviceDetail/DeviceDetail?deviceId=${ that.$store.state.devices[index].deviceId}`,
				})

			}else{//点击了删除
			let that =this;
			
			var res=uni.getStorage({
				key:"token",
				success(res) {
					uni.request({
						url:baseUrl+"/deleteDevice",
						data:{
							deviceId: that.$store.state.devices[index].deviceId,
							token:res.data},
							success() {
								that.refresh()
							}
					})
				}
			})
			}			
		},
		addDevice(){
			uni.navigateTo({
				url:"/pages/DeviceAdd/DeviceAdd"
			})
		},
		refresh(){
			let that = this
			uni.getStorage({
				key:'token',
				success(res){
				uni.request({
					url: baseUrl+"/getDevices",
					data:{
						token:res.data,
					},
					success(res) {
						that.$store.commit("refresh",res.data)
				}})
			}
		})
		},
		
	},
	// onLoad() {
	// 	this.timer = setInterval( () => {
	// 	    let that = this
	// 		uni.getStorage({
	// 			key:'token',
	// 			success(res){
	// 			uni.request({
	// 				url: baseUrl+"/getUserInfo",
	// 				data:{
	// 					token:res.data,
	// 				},
	// 				success(res) {

	// 				that.$store.commit("refresh",res.data)
	// 			}})
	// 			}
	// 		})	
	// 	}, 1000)
	// },
	// onUnload() {
	// 	if(this.timer) {  
	// 			clearTimeout(this.timer);  
	// 			this.timer = null;  
	// 	} 
	// }
};
</script>
<style>
.content-box {
	flex: 1;
	height: 100rpx;
	line-height: 44px;
	padding: 0 15px;
	position: relative;
	background-color: #fff;
	border: 1px solid #f5f5f5;
}
</style>