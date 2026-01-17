import { createRouter, createWebHistory, createWebHashHistory } from 'vue-router'
import routes from './router'

const router = createRouter({
// 这里使用history模式路由
  history: createWebHistory(),  
  routes,
})

export default router
// 以上代码创建了一个Vue Router实例，使用了createWebHistory()方法来启用HTML5 History模式。
// 如果你想使用hash模式路由，可以将createWebHistory()替换为createWebHashHistory()。
// 如果需要使用history模式路由，可以将上面的createWebHashHistory()替换为createWebHistory()，
// 但需要在服务器端进行配置，确保刷新页面时能够正确返回index.html文件。