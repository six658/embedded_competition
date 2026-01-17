<template>
    <view class="form">
        <view>
            <view class="title">设备名称:</view>
            <input class="uni-input" placeholder="请输入设备名称" v-model="name" />
        </view>
        <view v-if="value=='固定设备'">
            <view class="title">位置:</view>
            <input class="uni-input" placeholder="请输入设备位置" v-model="pos" />
        </view>
        <view>
            <view class="title" style="margin-bottom: 15rpx;">设备类型:</view>
            <u-radio-group v-model="value" @change="radioGroupChange" active-color="#8FBF9F">
                <u-radio
                    v-for="(item, index) in list" :key="index"
                    :name="item.name"
                    :disabled="item.disabled"
                >
                    {{item.name}}
                </u-radio>
            </u-radio-group>
        </view>
        <view>
            <view class="title">扫码录入设备信息</view>
            <button @click="getDeviceData" type="primary">录入信息</button>
        </view>

        <view class="title">设备号:{{deviceId}}</view>
        <view class="title" v-if="value=='固定设备'">视频源:{{video}}</view>
        <view v-else class="title" style="margin-right: 15rpx;">
            选择电子围栏
            <map style="width: 100%;height: 400rpx;" @tap="tap" :polygons="polygon" :markers="polygon[0].points"
                :latitude="latitude" :longitude="longitude">
            </map>
            <button @click="clear">清空围栏</button>
        </view>
        <button style="margin-top: 100rpx;" @click="add"> 添加设备</button>
    </view>
</template>

<script>
    const { baseUrl } = require('../../static/config.js');
    export default {
        data() {
            return {
                name: '',
                pos: '',
                deviceId: '',
                video: " ",
                tk: '',
                list: [
                    {
                        name: '固定设备',
                        disabled: false
                    },
                    {
                        name: '随身设备',
                        disabled: false
                    }
                ],
                // u-radio-group的v-model绑定的值如果设置为某个radio的name，就会被默认选中
                value: '固定设备',
                coordinate: {},
                polygon: [{
                    points: [],
                    strokeWidth: "2",
                    strokeColor: "#ff0000",
                    fillColor: "transparent"
                }],
                // 新增设置地图默认经纬度
                latitude: 34.79535,
                longitude: 113.65337
            };
        },
        methods: {
            tap(res) {
                console.log(res)
                let point = {}
                point.latitude = res.detail.latitude,
                    point.longitude = res.detail.longitude,
                    this.polygon[0].points.push(point)
            },
            clear() {
                this.polygon[0].points = []
            },
            getDeviceData() {
                let that = this //逆天,根本不理解为啥
                wx.scanCode({
                    success: function (res) {
                        console.log(res);
                        var result = JSON.parse(res.result)
                        that.deviceId = result.id
                        that.video = result.url
                    }
                });
            },
            add() {
                // let devices=this.$store.state.devices
                // devices.push({name:this.name,pos:this.pos,deviceId:this.deviceId,video:"this.video",id:this.$store.state.sum})
                // this.$store.state.sum=this.$store.state.sum+1//设备数量加一
                console.log(this.deviceId)
                let result = this.$store.state.devices.find(item => item.deviceId === this.deviceId) //查询现有的设备,检查是否已经添加过了
                if (typeof (result)!== "undefined") //如果结果不为空
                {
                    uni.showToast({
                        title: '设备已被添加过了',
                        duration: 1000,
                        icon: "error"
                    })
                }
                else {
                    this.coordinate = {//位置修改
                        latitude: 32.96068,
                        longitude: 112.49410,
                    }
                    let that = this;
                    if (this.value == "固定设备") { //添加的是固定设备
                        uni.getStorage({
                            key: "token",
                            success(res) {
                                uni.request({
                                    url: baseUrl + "/addDevice",
                                    data: {
                                        name: that.name,
                                        pos: that.pos,
                                        deviceId: that.deviceId,
                                        video: that.video,
                                        token: res.data
                                    },
                                    success() {
                                        that.refresh()
                                        console.log("刷新缓存")
                                    }
                                })
                            }
                        })
                    }
                    else { //添加的是随身设备
                        uni.getStorage({
                            key: "token",
                            success(res) {
                                uni.request({
                                    url: baseUrl + "/addPortableDevice",
                                    data: {
                                        name: that.name,
                                        deviceId: that.deviceId,
                                        token: res.data,
                                        x1: that.polygon[0].points[0],
                                        x2: that.polygon[0].points[1],
                                        y1: that.polygon[0].points[2],
                                        y2: that.polygon[0].points[3],
                                        areaCoordinates: that.polygon[0].points,
                                        elderlyCoordinate: that.coordinate
                                    },
                                    success(res) {
                                        that.refresh()
                                        uni.showToast({
                                            title: res.data.data,
                                            duration: 1000,
                                            icon: "success"
                                        })
                                    }
                                })
                            }
                        })
                    }

                    uni.navigateBack()
                }

            },
            refresh() {
                let that = this
                uni.getStorage({
                    key: 'token',
                    success(res) {
                        uni.request({
                            url: baseUrl + "/getDevices",
                            data: {
                                token: res.data,
                            },
                            success(res) {
                                that.$store.commit("refresh", res.data)
                            }
                        })
                    }
                })
            }
        }
    }
</script>

<style lang="scss">
   .form {
        background-color: rgb(248, 248, 248);
        height: 100vh;
       .title {
            padding-top: 55rpx;
            margin-left: 15rpx;
            font-size: 35rpx;
        }
       .uni-input {
            height: 70rpx;
            margin-top: 15rpx;
            padding-left: 15rpx;
            background-color: white;
        }
    }
</style>
