<script setup lang="ts">
import Upload from "@/components/utils/Upload.vue";
import {Timer} from '@element-plus/icons-vue'
import FileStore from "@/store/modules/Files";
import {storeToRefs} from "pinia";
import {computed, onMounted, ref} from "vue";
import request from "@/utils/request";
import {ElMessage} from "element-plus";

let store = FileStore()
let {files} = storeToRefs(store)
let loading = ref(false)
onMounted(async () => {
  loading.value = true
  await store.refresh()
  loading.value = false
})

interface File {
  key: String
  size: Number
  modifiedTime: String
}


// 处理下载
const handleDownLoad = (index: number, row: File) => {
  ElMessage.success("下载已在后台开始")
  loading.value = true
  request({
    url: "/downLoad",
    method: "GET",
    timeout: "0",
    params: {
      key: row.key
    },
    responseType: 'blob'
  }).then((res) => {
    let blob = new Blob([res], {type: "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet;"});
    // 为blob设置文件类型，这里以.xlsx为例
    let url = window.URL.createObjectURL(blob); // 创建一个临时的url指向blob对象
    let a = document.createElement("a");
    a.href = url;
    a.download = row.key;
    a.click();
    // 释放这个临时的对象url
    window.URL.revokeObjectURL(url);
    loading.value = false
    ElMessage.success("下载完成")
  })
}

//处理删除
const handleDelete = (index: number, row: File) => {
  request({
    url: "/deleteFile",
    method: "POST",
    params: {
      key: row.key
    }
  }).then(res => {
    if (res.code === 200) {
      store.refresh()
      ElMessage.success("删除成功")
    } else {
      ElMessage.error("删除失败")
    }
  })
  console.log(index, row)
}

//处理在线预览
const handleView = (index: number, row: File) => {
  if (row.key.endsWith(".ppt") || row.key.endsWith(".pptx") ||
      row.key.endsWith(".doc") || row.key.endsWith(".docx") ||
      row.key.endsWith(".xls") || row.key.endsWith(".xlsx")
  ) {
    request({
      url: "/getFileView",
      method: "GET",
      params: {
        key: row.key
      }
    }).then(res => {
      window.open("https://view.officeapps.live.com/op/view.aspx?src="+res.data, '_blank');
    })
  } else {
    ElMessage.warning("该文件类型不支持在线预览")
  }

}

//-----表格搜索----------
let search = ref('')
let FileTableData = computed(() =>
    files.value.filter(
        (data) =>
            !search.value ||
            data.key.toLowerCase().includes(search.value.toLowerCase())
    )
)
// --------------------


</script>

<template>
  <div class="container">
    <Upload></Upload>
    <el-table :data="FileTableData" style="width: 100%" v-loading="loading">
      <el-table-column label="上传时间" width="380">
        <template #default="scope">
          <div style="display: flex; align-items: center">
            <el-icon>
              <timer/>
            </el-icon>
            <span style="margin-left: 10px">{{ scope.row.modifiedTime }}</span>
          </div>
        </template>
      </el-table-column>
      <el-table-column label="文件名" width="380">
        <template #default="scope">
          <div style="display: flex; align-items: center">
            <span style="margin-left: 10px">{{ scope.row.key }}</span>
          </div>
        </template>
      </el-table-column>
      <el-table-column label="文件大小" width="380">
        <template #default="scope">
          <div style="display: flex; align-items: center">
            <span style="margin-left: 10px">{{ (scope.row.size / (1024 * 1024)).toFixed(2) }}MB</span>
          </div>
        </template>
      </el-table-column>
      <el-table-column label="操作">
        <template #header>
          <el-input v-model="search" size="small" placeholder="搜索"/>
        </template>
        <template #default="scope">
          <el-button size="small" type="primary" @click="handleView(scope.$index, scope.row)">在线预览</el-button>
          <el-button size="small" type="success" @click="handleDownLoad(scope.$index, scope.row)"
                     element-loading-text="Loading...">下载
          </el-button>
          <el-button
              size="small"
              type="danger"
              @click="handleDelete(scope.$index, scope.row)">删除
          </el-button>
        </template>
      </el-table-column>
    </el-table>
  </div>
</template>

<style scoped lang="scss">
.container {
  width: 100%;
}
</style>