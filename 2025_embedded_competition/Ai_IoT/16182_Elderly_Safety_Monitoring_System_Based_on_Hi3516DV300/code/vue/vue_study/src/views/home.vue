<script setup lang="ts">  
import {  
  Expand,  
  Histogram,  
  Monitor,  
  Notification,  
  User,  
  Refresh,  
  Setting,  
  FullScreen,  
  ArrowDown, Fold, Files  
} from "@element-plus/icons-vue";  
import {Ref, ref, UnwrapRef} from "vue";  

let fold = ref(true);  
const changeMenu = () => {  
  fold.value = !fold.value;  
}  
</script>  

<template>  
  <div class="body">  
    <!--    头部-->  
      <!--  标题-->  
      <div class="title">  
        <div>  
          <text>老人卫士</text>  
        </div>  
      </div>  

      <div class="tabbar">  
        <!--     顶部菜单栏左侧部分-->  
        <div style="display: flex;flex-direction: row">  
          <el-icon style="margin-right: 10px" @click="changeMenu">  
            <Expand v-if="fold"/>  
            <Fold v-else></Fold>  
          </el-icon>  

          <el-breadcrumb separator=">" style="color:#833500">  
            <el-breadcrumb-item>设备控制台</el-breadcrumb-item>  
            <el-breadcrumb-item>promotion detail</el-breadcrumb-item>  
          </el-breadcrumb>  
        </div>  

        <!--     顶部菜单栏右侧部分  -->  
        <div style="display: flex;flex-direction: row;align-items: center;margin-right: 10%">  
          <el-button type="primary" :icon="Refresh" circle></el-button>  
          <el-button type="primary" :icon="Setting" circle></el-button>  
          <el-button type="primary" :icon="FullScreen" circle></el-button>  
          <el-dropdown style="margin-left: 30px ">  
            <span>  
              admin  
              <el-icon>  
                <arrow-down/>  
              </el-icon>  
            </span>  
            <template #dropdown>  
              <el-dropdown-menu>  
                <el-dropdown-item>退出登录</el-dropdown-item>  
              </el-dropdown-menu>  
            </template>  
          </el-dropdown>  
        </div>  
    </div>  

    <!--    左侧菜单部分 F5ECD7-->  
        <el-menu  
            :router="true"  
            background-color="#f0fff3"  
            text-color="#5f5f5f"  
            active-text-color="#5f5f5f"  
            class="el-menu"  
        >  
          <el-menu-item index="/home/UserInfo">  
            <template #title>  
              <el-icon>  
                <User/>  
              </el-icon>  
              <span>用户中心</span>  
            </template>  
          </el-menu-item>  
          <el-sub-menu index="2">  
            <template #title>  
              <el-icon>  
                <Monitor/>  
              </el-icon>  
              <span>设备控制台</span>  
            </template>  
            <el-menu-item index="/home/DeviceManager">固定设备管理</el-menu-item>  
            <el-menu-item index="/home/PortableDeviceManager">随身设备管理</el-menu-item>  
            <el-menu-item index="/home/WarnConfig">设备报警管理</el-menu-item>  
          </el-sub-menu>  
          <el-sub-menu index="3">  
            <template #title>  
              <el-icon>  
                <Histogram/>  
              </el-icon>  
              <span>设备数据信息</span>  
            </template>  
            <el-menu-item index="/home/DeviceData">固定设备信息</el-menu-item>  
            <el-menu-item index="/home/PortableDeviceData">随身设备信息</el-menu-item>  
            <el-menu-item index="/home/WarningData">设备报警记录</el-menu-item>  
          </el-sub-menu>  
          <el-menu-item index="/home/FileData">  
            <el-icon><Files /></el-icon>  
            老人档案管理</el-menu-item>  
          <el-menu-item index="4" disabled>功能管理</el-menu-item>  
          <el-menu-item index="5" disabled>  
            <template #title>  
              <el-icon>  
                <Notification/>  
              </el-icon>  
              <span>通知管理</span>  
            </template>  
          </el-menu-item>  
        </el-menu>  

    <!--      右侧内容部分-->  
    <div class="content">  
      <router-view>  
      </router-view>  
    </div>  
  </div>  
</template>  

<style scoped lang="scss">  
.body {  
  font-family: $font-family;  
  font-weight: $font-wight;  
  background-color: #f0fff3; // 
  display: flex;  
  flex-direction: row;  
  flex-wrap: wrap;  
  width: 100%;  
  height: 100%;  

  .title {  
    height: 8vh;  
    width: 15%;  
    font-size: 50px;  
    display: flex;  
    flex-direction: column;  
    justify-content: center;  
    align-items: center;  
    background-color: #a8e6cf;  
  }  

  .tabbar {  
    width: 85%;  
    height: 8vh;  
    background-color: #a8e6cf;  
    display: flex;  
    flex-direction: row;  
    align-items: center;  
    justify-content: space-between;  
  }  

  .content {  
    width: 85%;  
    background-color: #f0fff3;  
  }  

  .el-menu {  
    height: 100%;  
    width: 15%;  
    background-color: #f0fff3;  
    el-menu{  
      width: 100%;  
      height: 100%;  
    }  
  }  
}  
</style>