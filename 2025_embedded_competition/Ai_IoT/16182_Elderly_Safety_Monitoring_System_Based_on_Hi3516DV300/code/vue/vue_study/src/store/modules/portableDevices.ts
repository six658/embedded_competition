import {defineStore} from "pinia";
import request from "../../utils/request";


let PortableDevices = defineStore("PortableDevices", {
    state: () => ({
        portableDevices: [],
        currentPortableIndex: 0,
        TotalPages:0
    }),
    actions: {
        refresh() {
            return new Promise((resolve, reject) => {
                request({
                    url: "/getPortableDevice",
                    params: {
                        token: localStorage.getItem("token")
                    },
                }).then(res => {
                    this.portableDevices = res.data
                    this.currentPortableIndex=0
                    this.TotalPages=this.portableDevices.length/10+1
                    resolve( res.data)
                })
            })
        },
        changeCurrentIndex(index: any){
            return new Promise((resolve,reject)=>{
                this.currentPortableIndex=index
                resolve("")
            })
        }
    },
    getters: {}
})

export default PortableDevices
