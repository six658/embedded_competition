import router from '@ohos.router';
import http from '@ohos.net.http';
import fetch from '@system.fetch';
export default {
    data: {
//        myUrl:"https://qianming.sinaapp.com/index.php/AndroidApi10/index/cid/qutu/lastId/",
        myUrl:"http://gj5grz.natappfree.cc/get_data/",
//        myUrl:"http://www.chinadaily.com.cn",
        info:"",
        infos:""
    },
    onInit() {
        this.title = "Hello World";
    },
    getUrl(e){
        this.myUrl=e.value;
    },
    submit() {
        var httprequest=http.createHttp()
        httprequest.request(this.myUrl,(error,data)=>{
            //err：错误信息  data：返回数据
            if(error){
                console.info("###################错误"+JSON.stringify(error))
                return
            }
            this.info=data.result
            this.infos=JSON.parse(this.info)
            console.log("#############"+this.infos.totalRow)

         })
    },

    goDetail(value,e)
    {
        router.push({
            url:"pages/detail/detail",
            params:{
                detail:this.infos.rows[value]
            }
        })
    }

}
