<script setup>
import {ref} from "vue";

const size=ref('large')
</script>

<template>
  <div class="container">
    <el-descriptions
        title="用户信息"
        direction="vertical"
        :column="4"
        :size="size"
        border
    >
      <el-descriptions-item label="用户名">IM</el-descriptions-item>
      <el-descriptions-item label="电话">19547009701</el-descriptions-item>
      <el-descriptions-item label="地点" :span="2">郑州</el-descriptions-item>
      <el-descriptions-item label="工作地点">
        <el-tag size="small">郑州轻工业大学</el-tag>
      </el-descriptions-item>
      <el-descriptions-item label="住址"
      >郑州市高新区科学大道136号
      </el-descriptions-item>
    </el-descriptions>
  </div>

</template>

<style scoped lang="scss">
.container{
  height: fit-content;
  padding: 30px;
  width: calc(100% - 60px);
}
</style>