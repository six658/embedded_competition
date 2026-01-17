<script setup lang="ts">
import {onMounted, ref} from "vue";
import {useRouter} from "vue-router";
import {ElMessage, ElNotification} from "element-plus";
import {getTimeElNotification} from "./utils/timeNote"
import request from "@/utils/request";
//data
let $router = useRouter()

onMounted(() => {
  let token = localStorage.getItem("token")
  if (token) {
    request({
      url: "/checkLogin",
      method: "get",
      params: {
        token: localStorage.getItem("token")
      }
    }).then(res => {
      if (res.code===200){
        console.log(res)
        getTimeElNotification()
        $router.push("/home/UserInfo")
      }else {
        $router.push("/login")
      }
    })
  } else {
    $router.push("/login")
  }

})

</script>
<template>
  <router-view class="app"></router-view>
</template>
<style scoped lang="scss">
.app {
  width: 100%;
  height: fit-content;
  background-color: #f0fff3;//#F5ECD7
}

</style>