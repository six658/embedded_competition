<script setup lang="ts">
import {onUnmounted, ref} from 'vue'
import type { TableColumnCtx, TableInstance } from 'element-plus'
import {onMounted} from "vue";
import request from "@/utils/request";


let tableData =ref( [])
let loading = ref(true)
const tableRef = ref<TableInstance>()
let timer = null
const formatter = (row: WarnData) => {
  return row.address
}
const filterTag = (value: string, row: WarnData) => {
  return row.tag === value
}

const refreshInterval=()=>{
  timer =  setInterval(()=>{
    request({
      url:"/getWarnData",
      params:{
        token:localStorage.getItem("token")
      }
    }).then(res=>{
      tableData.value=res.data
    })
  },5000)
}

onMounted(()=>{
  loading.value=true
    request({
      url:"/getWarnData",
      params:{
        token:localStorage.getItem("token")
      }
    }).then(res=>{
      tableData.value=res.data
    })
  loading.value=false
  refreshInterval()
})

onUnmounted(()=>{
  timer=null
})

//样例
interface WarnData {
  date: string
  name: string
  address: string
  tag: string
}
</script>

<template>
  <div class="container">
    <el-table ref="tableRef" row-key="date" :data="tableData" style="width: 100%" v-loading="loading">
      <el-table-column
          prop="date"
          label="日期"
          sortable
          width="180"
          column-key="date"
      />
      <el-table-column prop="name" label="设备名称" width="180"/>
      <el-table-column prop="address" label="地址" :formatter="formatter"/>

      <el-table-column
          prop="tag"
          label="警报类型"
          width="100"
          :filters="[
        { text: '摔倒', value: '摔倒'},
        { text: '有害气体',value:'有害气体'},
        {text : '温度异常',value:'温度异常'}
      ]"
          :filter-method="filterTag"
          filter-placement="bottom-end"
      >
        <template #default="scope">
          <el-tag
              :type="scope.row.tag === '温度' ? 'warning' : 'danger'"
              disable-transitions
          >{{ scope.row.tag }}
          </el-tag
          >
        </template>
      </el-table-column>
    </el-table>
  </div>
</template>

<style scoped lang="scss">
.container{
  width: 100%;
}
</style>