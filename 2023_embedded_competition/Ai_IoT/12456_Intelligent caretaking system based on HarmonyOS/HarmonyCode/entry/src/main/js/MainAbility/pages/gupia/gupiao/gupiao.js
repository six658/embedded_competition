export default {
    data: {
        guZhis: [
            {
                "code": "sh000001", "name": "上证指数", "checked": false
            },
            {
                "code": "sz399001", "name": "深圳成指", "checked": false
            },
            {
                "code": "sz399006", "name": "创业板指", "checked": false
            },
        ],
        guPiaos: [
            {
                "code": "sh600008", "name": "首创股份", "checked": false
            },
            {
                "code": "sz000878", "name": "云南铜业", "checked": false
            },
            {
                "code": "sh600009", "name": "上海机场", "checked": false
            },
            {
                "code": "sh601988", "name": "中国银行", "checked": false
            },
        ],
    },
    onInit() {
        this.title = "Hello World";
    }
}
