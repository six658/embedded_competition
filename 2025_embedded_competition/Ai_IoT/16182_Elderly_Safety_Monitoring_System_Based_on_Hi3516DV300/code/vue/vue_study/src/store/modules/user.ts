
import {defineStore} from "pinia"
import request  from "../../utils/request"


let UserStore = defineStore("user",{
    state:()=>{
        return{
            token:""
        }
    },
    actions:{
        async userLogin (username:String,password:String) {
            let result:any = await request({
                 url: "/loginweb",
                 method: "GET",
                 params: {
                     username:username,
                     password:password
                 },
             })
            if(result.code==200){
                localStorage.setItem("token",result.data)
                this.token=result.data
            }else {
                throw new Error("错误")
            }

        }
    },getters:{

    }

})


export default  UserStore