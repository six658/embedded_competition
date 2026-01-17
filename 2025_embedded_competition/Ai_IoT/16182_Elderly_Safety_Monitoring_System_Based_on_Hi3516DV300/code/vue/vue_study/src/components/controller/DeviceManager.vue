<script setup lang="ts">
import {onMounted, reactive, ref} from 'vue'
import deviceTable from "@/components/tables/DeviceTable.vue"
onMounted(()=>{

})


</script>

<template>
  <div class="container">
    <!--    设备表格-->
    <div>
      <el-text style="font-size: 30px;color: #5f5f5f;font-weight: 700" type="primary">固定设备管理</el-text>
    </div>

    <div style="display: flex;flex-direction: column;align-items: center">
      <div class="table">
        <el-text size="large">设备列表</el-text>
        <deviceTable :mode='"1"'>

        </deviceTable>
      </div>
    </div>

    <!-- 设备添加部分-->
    <div>
      <el-text style="font-size: 30px;color: #5f5f5f;font-weight: 700" type="primary">固定设备添加</el-text>
      <div style="margin: 20px">
        <el-text size="large" type="info" >为了方便您,请使用微信小程序进行添加</el-text>
      </div>
    </div>

  </div>

</template>

<style scoped lang="scss">
.container {
  width: calc(100% - 60px);
  //减掉两边的padding
  height: fit-content;
  padding: 30px;
  color: $--text-100;//$--text-100


  .table { //设备列表
    background-color: #ffff;//$--bg-200
    border-radius: 10px;
    margin: 20px;
    height: 70%;
    width: fit-content;
    padding: 10px;

    p:hover {
      border: black solid 1px;
      background-color: $--primary-200;
    }

    p {
      display: flex;
      flex-direction: row;
      align-items: center;
      color: $--text-200;
      width: 100%;
      height: 30px;
      margin: 0;
      margin-bottom: 10px;
      border-radius: 5px;
      background-color: $--primary-100;
    }
  }

  //第二栏,新增设备
  .data1-2 {
    background-color: $--bg-200;
    border-radius: 10px;
    margin: 20px;
    height: 60%;
    padding: 10px;

  }

}
</style>