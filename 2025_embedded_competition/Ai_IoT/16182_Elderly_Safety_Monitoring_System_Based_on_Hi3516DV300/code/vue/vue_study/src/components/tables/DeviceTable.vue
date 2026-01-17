<script setup lang="ts">
import DeviceStore from "@/store/modules/Devices";
import {storeToRefs} from "pinia";
import {computed, markRaw, nextTick, onMounted, reactive, ref, toRaw} from "vue";
import request from "@/utils/request";
import {ElMessage, ElTable} from "element-plus";

let store = DeviceStore()
let {devices} = storeToRefs(store)

//定义表格展示的格式
defineProps({
  mode: {
    type: String,
    default: "1",
  },
})

let loading = ref(false)//整个表格的刷新动画
let loading2 = ref(false)


onMounted(async () => {
  loading.value = true
  await store.refresh()
  loading.value = false
})


// ----处理点击编辑按钮-------
let dialogFormDetailVisible = ref(false)
const formLabelWidth = '140px'
let dialogForm = reactive({
  name: '',
  deviceId: '',
  video: "",
  pos: '',
})
const handleClickEdit = (index) => {
  dialogForm.name = devices.value[index].name
  dialogForm.deviceId = devices.value[index].deviceId
  dialogForm.video = devices.value[index].video
  dialogForm.pos = devices.value[index].pos
  dialogFormDetailVisible.value = true
}

const submitDeviceForm = () => {
  loading.value = true;//开起加载动画
  dialogFormDetailVisible.value = false
  request({
    url: "/updateDevice",
    params: {
      deviceId: dialogForm.deviceId,
      pos: dialogForm.pos,
      name: dialogForm.name,
      token: localStorage.getItem("token")
    }
  }).then(async (res) => {
    if (res.code == 200) {
      await store.refresh()//刷新表格数据
      loading.value = false;//关闭加载动画
    } else {
      ElMessage.error({message: "修改失败,错误"})
      loading.value = false
    }
  })
}
// ---------------------


// ------处理点击删除部分-------
let removeDeviceId = ref("00000000000")
let dialogFormRemoveVisible = ref(false)
const CancelHandler = () => {
  dialogFormRemoveVisible.value = false
}
const ConfirmHandler = () => {
  loading.value = true;//开起加载动画
  dialogFormRemoveVisible.value = false//关闭删除提示框
  request({
    url: "/deleteDevice",
    params: {
      deviceId: removeDeviceId.value,
      token: localStorage.getItem("token")
    }
  }).then(async res => {
    if (res.code == 200) {
      await store.refresh()//刷新表格数据
      loading.value = false;//关闭加载动画
    } else {
      ElMessage.error({message: "修改失败,错误"})
      loading.value = false
    }
  })

}
const handleClickRemove = (row) => {
  console.log(row)
  removeDeviceId.value = row.deviceId
  dialogFormRemoveVisible.value = true
}
// --------------------


//-------改变当前界面查看的设备-------
const handleClickDetail = async (index: any) => {
  loading2.value = true
  store.changeCurrentIndex(index)
  setTimeout(() => {
    loading2.value = false
  }, 500)
  console.log("设备索引改变了:", index)
}
// --------------------


//--------单选按钮相关功能-------
const multipleTableRef = ref<InstanceType<typeof ElTable>>()
const multipleSelection = ref<[]>([])
const handleSelectionChange = (val: []) => {
  multipleSelection.value = val
}

const deleteSelected=()=>{
  let list = toRaw(multipleSelection.value)
  let deleteArray=[]
  list.forEach(el=>{
    deleteArray.push(el.deviceId)
  })
  request({
    url:"/Bulkdeletion",
    params:{
      token:localStorage.getItem("token"),
      deleteArray:JSON.stringify(deleteArray)
    }
  }).then(res=>{
    if(res.code==200){
      store.refresh();
    }
  })
}
// --------------------

//-----表格搜索----------
const search = ref('')

const filterTableData = computed(() =>
    devices.value.filter(
        (data) =>
            !search.value
            || data.name.toLowerCase().includes(search.value.toLowerCase())
            || data.pos.toLowerCase().includes(search.value.toLowerCase())
    )
)
// --------------------

// devices->>filterTableData->>TableData数据处理过程
//--------分页器---------
let currentPage = ref(1);
const pageSize = ref(15);//一页展示的设备个数
let totalPages = computed(() => {
  return filterTableData.value.length
})
// --------------------

</script>

<template>
  <!--编辑对话框-->
  <el-dialog v-model="dialogFormDetailVisible" title="编辑设备信息" width="500" >
    <el-form :model="dialogForm">
      <el-form-item label="设备名称" :label-width="formLabelWidth">
        <el-input v-model="dialogForm.name" autocomplete="off"/>
      </el-form-item>
      <el-form-item label="设备ID" :label-width="formLabelWidth">
        <el-input v-model="dialogForm.deviceId" autocomplete="off" disabled/>
      </el-form-item>
      <el-form-item label="设备位置" :label-width="formLabelWidth">
        <el-input v-model="dialogForm.pos" autocomplete="off"/>
      </el-form-item>
      <el-form-item label="设备视频源" :label-width="formLabelWidth">
        <el-input v-model="dialogForm.video" autocomplete="off"/>
      </el-form-item>
    </el-form>
    <template #footer>
      <div class="dialog-footer">
        <el-button @click="dialogFormDetailVisible = false">取消</el-button>
        <el-button type="primary" @click="submitDeviceForm">
          提交
        </el-button>
      </div>

    </template>
  </el-dialog>
  <!---->

  <!--  删除选项对话框-->
  <el-dialog
      v-model="dialogFormRemoveVisible"
      title="提示"
      width="500"
  >
    <span>是否确认删除</span>
    <template #footer>
      <div class="dialog-footer">
        <el-button @click="CancelHandler">取消</el-button>
        <el-button type="danger" @click="ConfirmHandler ">确认</el-button>
      </div>
    </template>
  </el-dialog>
  <!---->


  <div class="container">
    <el-table :data="filterTableData.slice((currentPage-1)*pageSize,currentPage*pageSize)"
              style="width:100%"
              v-loading="loading"
              @selection-change="handleSelectionChange"
              ref="multipleTableRef">
      <el-table-column type="selection" width="55"/>
      <el-table-column prop="name" label="设备名称" width="260"/>
      <el-table-column prop="pos" label="设备位置" width="260"/>
      <el-table-column prop="deviceId" label="设备ID" width="260"/>
      <el-table-column label="操作" width="260">
        <template #header>
          <el-input v-model="search" size="small" placeholder="Type to search" />
        </template>
        <template #default="scope" v-if='mode==="1"'>
          <el-button type="success" size="small" @click="handleClickEdit(scope.$index)">编辑</el-button>
          <el-button type="danger" size="small" @click.prevent="handleClickRemove(scope.row)">删除</el-button>
<!--          对于“查看”按钮，你使用了 scope.$index，这个 $index 是当前页面的索引，而不是全局的索引。当你进行搜索筛选或分页后，每一页的索引都会从0开始。
              你可以尝试直接使用 scope.row 来获取当前行的数据，例如：
              <el-button type="primary" size="small" @click="handleClickDetail(scope.row)" v-loading="loading2">查看
              </el-button>
              然后在 handleClickDetail 方法中，接收当前行的数据：
              const handleClickDetail = (row) => {
              console.log(row); // 输出当前行的数据，你可以看到当前行的设备ID，名称等信息
              // 根据 row 的内容进行你的操作
};-->
        </template>
        <template #default="scope" v-else>
          <el-button type="primary" size="small" @click="handleClickDetail(scope.$index+(currentPage-1)*pageSize)" v-loading="loading2">查看
          </el-button>
        </template>
      </el-table-column>
    </el-table>
    <div v-if="multipleSelection.length!=0">
      <el-button type="danger" plain @click="deleteSelected">删除所选</el-button>
    </div>
    <div class="example-pagination-block">
      <el-pagination layout="prev, pager, next" background
                     :page-size="20"
                     :total="totalPages"
                     v-model:current-page="currentPage"
      />
    </div>
  </div>
</template>

<style scoped lang="scss">
.container {
  width: 100%
}
</style>
