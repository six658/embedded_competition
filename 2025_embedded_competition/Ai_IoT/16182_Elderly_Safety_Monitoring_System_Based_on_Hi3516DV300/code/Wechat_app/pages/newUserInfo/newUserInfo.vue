<template>
	<view class="body">
		<button class="button1" open-type="chooseAvatar" @chooseavatar="onChooseAvatar">
			<image :src="AvatarUrl"></image>
		</button> 
		<view class="text" >点击选择头像</view>
		<input type="nickname" class="weui-input" placeholder="请输入昵称" v-model="NickName"/>
		<view class="line"></view>
		<button @click="submit" style="background-color: limegreen;color: white;">完成用户信息设置</button>
	</view>
</template>

<script>
	const { baseUrl } = require('../../static/config.js');
	const defaultAvatarUrl = 'https://mmbiz.qpic.cn/mmbiz/icTdbqWNOwNRna42FI242Lcia07jQodd2FJGIYQfG0LAJGFxM4FbnQP6yfMxBgJ0F3YRqJCJ1aPAK2dQagdusBZg/0'
	export default {
		data() {
			return {
				AvatarUrl : defaultAvatarUrl,
				NickName :'',
				Token:''
			};
		},
		methods:{
			// onChooseAvatar(e) {
			// 	console.log(e.detail.avatarUrl)
			//     this.AvatarUrl = e.detail.avatarUrl
			//   },
			// 选择头像
			  onChooseAvatar(e) {
				console.log(e.detail.avatarUrl);
				this.AvatarUrl = e.detail.avatarUrl;
				// **新增部分：**
				// 如果是网络图片，先将其保存到本地
				if (this.AvatarUrl.indexOf("https") === 0) {  // 如果头像是网络图片
				  uni.downloadFile({
				      url: this.AvatarUrl,
				      success: (downloadRes) => {
				          if (downloadRes.statusCode === 200) {
				              this.AvatarUrl = downloadRes.tempFilePath;
				              console.log("下载成功，头像本地路径为：", this.AvatarUrl);
				              // 可以在此处添加一个检查文件是否存在的逻辑（可选）
				              uni.getFileSystemManager().stat({
				                  filePath: this.AvatarUrl,
				                  success: (statRes) => {
				                      console.log("文件存在，大小为：", statRes.size);
				                  },
				                  fail: (err) => {
				                      console.log("文件不存在或获取信息失败：", err);
				                  }
				              });
				          } else {
				              console.log("下载失败，statusCode:", downloadRes.statusCode);
				          }
				      },
				      fail: (err) => {
				          console.log("下载文件失败:", err);
				      }
				  });
				}
			  },
			  submit(){
				  let that = this
				  this.Token=uni.getStorageSync("token")
				  if(this.vali()==true){//简单校验一下
				  console.log(this.Token)			  
				  
				  uni.uploadFile({ //获取永久的头像链接
				  	filePath: that.AvatarUrl,
					header: { "Content-Type": "multipart/form-data" },
				  	name: 'file',
				  	url: baseUrl+"/upload",//服务器端接收图片的路径
				  	fail:function(res){
				  	  console.log(res);//发送失败回调，可以在这里了解失败原因
					  console.log(that.AvatarUrl)
				  	},
					success: (result) => {
						console.log(result)
							if(result.statusCode==200){
								uni.setStorageSync('avatarUrl',result.data)//持久化到内存中
								uni.setStorageSync('nickName',that.NickName)//持久化到内存中
								uni.setStorageSync('token',that.Token)//持久化到内存中
					
								uni.request({
									url:baseUrl+"/submitUserInfo", 
									data:{
										avatarUrl:result.data,
										nickName:that.NickName,
										token:that.Token
									}
								})
								uni.switchTab({
									url:'/pages/main/main'
								})
							}else{
								uni.showToast({
									title: '用户请求错误',
									duration: 1000,
									icon: "error"
								})
							}
						
							
					    }
					})
				  }
			  },
			  vali(){
				  console.log(this.NickName)
				  if(this.NickName==''||this.AvatarUrl==''){
					  uni.showToast({
					  	title: '用户信息不全',
					  	duration: 1000,
					  	icon: "error"
					  })
					  return false
				  }
				  else
					return true
			  }
			
		}
	}
</script>

<style lang="scss" scoped>
.body{
	display: flex;
	flex-direction: column;
	align-items: center;
	padding-top: 200rpx;
	.button1{
		width: 200rpx;
		height: 200rpx;
		
		image{
				max-width: 100%;
				max-height: 100%;
		}
	}
	.text{
		color: darkgray;
	}
	
	.weui-input{
		width: 400rpx;
		margin-top: 90rpx;
		
	}
	
	.line{
		width: 400rpx;
		height: 3rpx;
		background-color: darkgray;
		margin-bottom: 190rpx; 
	}
}
	
</style>
