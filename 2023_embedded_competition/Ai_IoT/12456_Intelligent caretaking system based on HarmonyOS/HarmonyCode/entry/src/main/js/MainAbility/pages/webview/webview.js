import router from '@ohos.router';
import http from '@ohos.net.http'
export default {
    data: {
        myUrl: "",
        webUrls: [
            {
                name: "百度", url: "https://www.baidu.com/index.htm","info":""
            },
            {
                name: "bilibili", url: "https://www.bilibili.com","info":""
            },
            {
                name: "华为", url: "https://www.huawei.com/cn/","info":""
            }

        ],

    },
    onInit() {

    },
    getUrl(e) {
        this.myUrl = e.value
    },
    submit() {
        router.push({
            url: "pages/webPage/webPage",
            params: {
                myUrl: this.myUrl
            }
        })
    },
    goWeb(val){
        router.push({
            url:"pages/webPage/webPage",
            params:{
                myUrl:this.webUrls[val].url
            }
        })
    },
    subreq(){
        var httprequest = http.createHttp()
        httprequest.request(this.myUrl, (err, data) => {
            if (err) {
                console.info("错误：" + err.data)
                return
            }
            this.info = data.result
        })
    }
}
