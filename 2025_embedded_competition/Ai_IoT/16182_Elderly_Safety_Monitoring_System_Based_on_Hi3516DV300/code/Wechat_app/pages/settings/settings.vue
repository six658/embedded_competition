<template>
	<view style="background-color: #E8FFE8;width: 750rpx;height: 100vh;">
		<view>
			<u-cell-group>
				<u-cell icon="list" title="固定设备管理" :arrow="true"  @click="goDevices"></u-cell>
				<u-cell icon="map" title="随身设备管理" :arrow="true"  @click="goPortable"></u-cell>
				<u-cell icon="chat" title="通知管理" :arrow="true"  @click="goNotice"></u-cell>
				<u-cell icon="grid" title="功能管理" :arrow="true"  @click="goFunction"></u-cell>
				<u-cell icon="/static/bot.jpg" title="智能体分析" :arrow="true" @click="goAgent"></u-cell>
			</u-cell-group>
		</view>
	</view>
</template> 

<script>
	export default {
		data() {
			return {
			};
		},
		methods:{
			goDevices(){
				// uni.scanCode({
				// 	onlyFromCamera: true,
				// 	success: function (res) {
				// 		console.log('条码类型：' + res.scanType);
				// 		console.log('条码内容：' + res.result);
				// 	}
				// });
				uni.navigateTo({
					url:'/pages/devices/devices'
				})
			},
			goNotice(){
				uni.navigateTo({
					url:"/pages/notice/notice"
				})
			},
			goPortable(){
				uni.navigateTo({
					url:"/pages/PortableDevices/PortableDevices"
				})
			},
			goFunction(){
				uni.navigateTo({
					url:"/pages/function/function"
				})
			},
			goAgent() {
			    // 导航到包含 web-view 组件的页面，并传递外部链接
			    uni.navigateTo({
			        url: `/pages/webview/webview?url=${encodeURIComponent('https://speech.actoncode.cn/agent/chat?vid=6222419083&userId=4843291')}`
			    });
			}
			
		}
		
	}
</script>

<style lang="scss">
	u-cell{
		height: 200rpx;
	}
</style>