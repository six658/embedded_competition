import { createApp } from 'vue'
import './style.css'
import App from './App.vue'

import Router from './router'


/* 引入 ElementPlus */
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'



// createApp(App).mount('#app')


const app = createApp(App);
app.use(ElementPlus)
app.use(Router)
app.mount('#app')