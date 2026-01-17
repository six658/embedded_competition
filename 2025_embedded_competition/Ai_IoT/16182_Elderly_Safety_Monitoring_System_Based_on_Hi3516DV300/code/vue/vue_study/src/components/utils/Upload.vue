<script setup lang="ts">
import {UploadFilled} from '@element-plus/icons-vue'
import request from "@/utils/request";
import {ref} from "vue";
import FileStore from "@/store/modules/Files";
import {storeToRefs} from "pinia";
import {ElMessage} from "element-plus";

let store = FileStore()

let loading = ref(false)
const uploadFile = (item) => {
  loading.value = true
  let token = sessionStorage.getItem("token");
  let fileObj = item.file;
  const form = new FormData(); // FormData 对象
  form.append("file", fileObj); // 文件对象  'upload'是后台接收的参数名
  form.append("token", token);
  request({
    url: "/Fileupload",
    method: "POST",
    timeout: '0',//永不超时
    headers: {
      'Content-Type': 'multipart/form-data'
    },
    data: form
  }).then(res => {
    if (res.code === 200) {
      store.refresh()
      loading.value = false
      ElMessage.success("上传成功")
    } else
      ElMessage.error("上传错误")
  })
}
</script>

<template>
  <el-upload
      class="upload-demo"
      drag
      action=""
      :http-request="uploadFile"
      multiple
      v-loading="loading"
  >
    <el-icon class="el-icon--upload">
      <upload-filled/>
    </el-icon>
    <div class="el-upload__text">
      请拖动文件到此处<em>点击选择文件</em>
    </div>
    <template #tip>
      <div class="el-upload__tip">
        文件大小不得超过250M
      </div>
    </template>
  </el-upload>
</template>

