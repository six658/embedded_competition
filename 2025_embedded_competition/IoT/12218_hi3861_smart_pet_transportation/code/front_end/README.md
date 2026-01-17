# 安心宠必达-前端代码文件夹

#### 介绍

前端程序基于Vue3与Element Plus,构建用户登录注册页面、监控页面、回放页面与异常记录页面。

#### 目录结构

```
└─demo
    │  index.html
    │  package-lock.json
    │  package.json
    │  vite.config.js
    │  
    ├─public
    │      vite.svg
    │      
    └─src
        │  App.vue
        │  main.js
        │  router.config.js
        │  style.css
        │  
        ├─assets
        │  │  app2.png
        │  │  favicon.ico
        │  │  vue.svg
        │  │  
        │  └─js
        │          changeURL.js
        │          dataGrouper.js
        │          getCameraInformation.js
        │          getCameraInformationByDate.js
        │          getLatestData.js
        │          jsonParser.js
        │          mqttControl.js
        │          timeUtil.js
        │          
        ├─components
        │      DataBlock.vue
        │      HlsPlayer.vue
        │      HomePage.vue
        │      Information.vue
        │      MJPEGPlayer.vue
        │      Register.vue
        │      TenMinutesCompositeInformaion.vue
        │      UserAuth.vue
        │      
        ├─img
        │      logo.png
        │      
        ├─router
        │      index.js
        │      
        └─views
                Home.vue

```



#### 技术栈

前端框架:Vue3<br>

UI组件库:Element Plus<br>

路由管理:Vue Router<br>

构建工具:Vite<br>

#### 环境依赖

Node.js:20.18或更高    
npm:10.9.2或更高    
浏览器:Chrome、Edge等主流浏览器   

#### 快速开始

##### 1.安装依赖

需要使用npm install 安装以下依赖：

```
├── @element-plus/icons-vue@2.3.1
├── @vitejs/plugin-vue@5.2.4
├── amfe-flexible@2.2.1
├── axios@1.9.0
├── cors@2.8.5
├── element-plus@2.10.1
├── hls.js@1.6.5
├── sass-loader@16.0.5
├── sass@1.89.1
├── unplugin-auto-import@19.3.0
├── unplugin-element-plus@0.10.0
├── unplugin-vue-components@28.7.0
├── video.js@8.23.3
├── videojs-contrib-hls@5.15.0
├── vite@6.3.5
├── vue-router@4.5.1
└── vue@3.5.16
```

##### 2.启动开发服务器

运行以下命令启动开发服务器：

```
npm run dev
```

项目将在浏览器中自动打开，默认地址为 `http://localhost:5173`。
