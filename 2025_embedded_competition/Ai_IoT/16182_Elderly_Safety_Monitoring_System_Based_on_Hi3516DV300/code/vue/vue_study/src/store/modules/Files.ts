
import {defineStore} from "pinia"
import request from "../../utils/request";


let FileStore = defineStore("files",{
    state:()=>{
        return{
            files:[]
        }
    },
    actions: {
        async refresh(){
            return new Promise((resolve,reject)=>{
                request({
                    url: "/getFileList",
                    method:"GET",
                }).then(res=>{
                    this.files=res.data
                    console.log(res)
                })
                resolve("")
            })
        }
    }
})


export default  FileStore