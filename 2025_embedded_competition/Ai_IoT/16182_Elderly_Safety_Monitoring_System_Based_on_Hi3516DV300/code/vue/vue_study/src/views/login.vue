<script setup lang="ts">
import UserStore from "@/store/modules/user"
import {useRouter} from "vue-router";
import {ref} from "vue";
import {User, Lock} from "@element-plus/icons-vue"
import {ElMessage, ElNotification, FormInstance} from "element-plus";
import {getTimeElNotification} from "@/utils/timeNote"
import type { FormProps } from 'element-plus'

const labelPosition = ref<FormProps['labelPosition']>('right')

let loading = ref(false)


//data
let userStore = UserStore()
let $router = useRouter()

let form = ref({
  username: "",
  password: "",
})

let loginForm=ref<FormInstance>()//提交后生成的表单,用来验证




const rules={
  username:[
    {required: true, message: '用户名不能为空', trigger: 'change'},
    { min: 3, message: '用户名不能少于三位', trigger: 'change' },
  ],
  password:[
    { required: true, message: 'Please input Activity name', trigger: 'blur' },
    { min: 5, max: 20, message: '密码长度应为5到20位', trigger: 'blur' },
  ]
}


//method
const login = async (formEl: FormInstance | undefined) => {
  loading.value=true
  if (!formEl) return
  await formEl.validate(async (valid) => {
    if (valid) {
      console.log('submit!')
      try {
        await userStore.userLogin(form.value.username,form.value.password)
        $router.push("/home/UserInfo")
        getTimeElNotification()
      } catch (err) {
        loading.value = false
        ElMessage.error("登录失败")
      }
    } else {
      loading.value=false
      ElMessage.error("输入错误")
      return false//不知道干啥的
    }
  })


  }
</script>

<template>
  <div class="body">
    <el-row>
      <el-col :span="12"></el-col>
      <el-col :span="12">
        <div class="form">
          <el-form :label-position="labelPosition" style="max-width: 600px" label-width="auto" ref="loginForm"
                   :model="form" :rules="rules">
            <h1>慧瞳守护</h1>
            <h2>欢迎您</h2>
            <el-form-item label="用户名" prop="username">
              <el-input v-model="form.username" style="width: 240px" placeholder="用户名" :prefix-icon="User"/>
            </el-form-item>
            <el-form-item label="密码" prop="password">
              <el-input v-model="form.password" style="width: 240px" type="password" placeholder="密码"
                        :prefix-icon="Lock" :show-password="true"/>
            </el-form-item>
            <el-form-item>
              <el-button :loading="loading" type="primary" size="large" @click="login(loginForm)"> 登录</el-button>
            </el-form-item>
          </el-form >
        </div>
      </el-col>
    </el-row>
  </div>
</template>

<style scoped lang="scss">
.body {
  position: absolute;
  width: 100%;
  height: 100%;
  background: $background;
  background-size: $background-size;

  .form {
    position: relative;
    width: 50%;
    top: 30vh;
    background-color:#abbec5;
    padding: 20px;
    border-radius: 10px;

    h1 {
      color: white;
      font-size: 25px;
    }

    h2 {
      font-size: 20px;
      color: white;
    }

  }

}

</style>