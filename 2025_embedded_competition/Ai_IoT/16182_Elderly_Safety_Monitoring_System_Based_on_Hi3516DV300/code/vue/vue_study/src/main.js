import { createApp } from 'vue'
import App from './App.vue'
import ElementPlus, { timeUnits } from 'element-plus'
import 'element-plus/dist/index.css'
import router from "@/router/router"
import pinia from "@/store/index";

//================coze机器人================
// 太牛逼了,就这几行
// new CozeWebSDK.WebChatClient({
//     config: {
//         bot_id: '7362532734452957189'
//     },
//     componentProps: {
//         title: 'Coze',
//         lang: 'zh-CN'
//     }
// })

new CozeWebSDK.WebChatClient({
    config: {
        bot_id: '7497499518625972263'
    },
    componentProps: {
        title: 'Coze',
        lang: 'zh-CN'
    },
    auth: {
        type: 'token',
        token: 'pat_8zLHOQV6ueKgt08rEUfTl8lwa7ienqrh8bHyPwCNkcO8hB6Lrb0yzWORsidbjO1R',
        onRefreshToken: function () {
            return 'pat_8zLHOQV6ueKgt08rEUfTl8lwa7ienqrh8bHyPwCNkcO8hB6Lrb0yzWORsidbjO1R'
        }
    }
})
//===========================================
// import  "@/style/index.scss"
createApp(App).use(ElementPlus)
    .use(router)
    .use(pinia)
    .mount('#app')
