import { defineStore } from "pinia";
import request from "../../utils/request";


let DeviceStore = defineStore("DeviceStore", {
    state: () => {
        return {
            devices: [],
            currentDeviceIndex: 0
        }
    },
    actions: {
        refresh() {
            return new Promise((resolve, reject) => {
                request({
                    url: '/getDevices',
                    params: {
                        token: localStorage.getItem("token")
                    },
                    method: "get"
                }).then(res => {
                    this.devices = res
                    this.currentDeviceIndex = 0//置零
                    resolve(res)
                })
            })
        },
        changeCurrentIndex(index: any) {
            return new Promise((resolve, reject) => {
                this.currentDeviceIndex = index
                resolve("")
            })
        }
    },


})

export default DeviceStore;
