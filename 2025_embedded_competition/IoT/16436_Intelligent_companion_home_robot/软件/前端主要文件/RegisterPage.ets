import router from '@ohos.router';
import preferences from '@ohos.data.preferences';
import { Action } from '@ohos.multimodalInput.touchEvent';
import { request, RegisterRequest, RegisterResponse } from '../common/api';
import http from '@ohos.net.http';

interface SimpleRegisterRequest {
  username: string;
  password: string;
  email: string;
}

@Entry
@Component
struct RegisterPage {
  @State username: string = '';
  @State email: string = '';
  @State password: string = '';
  @State isLoading: boolean = false;
  @State registerError: string = '';
  private storage: preferences.Preferences | null = null;

  aboutToAppear() {
    this.initStorage();
  }

  async initStorage() {
    try {
      const context = getContext(this);
      this.storage = await preferences.getPreferences(context, 'user_preferences');
    } catch (error) {
      console.error('初始化存储失败:', error);
    }
  }

  private validateInputs(): boolean {
    if (!this.username.trim()) {
      this.registerError = '请输入用户名';
      return false;
    }
    if (this.username.length < 3) {
      this.registerError = '用户名至少3个字符';
      return false;
    }
    if (!this.email.trim()) {
      this.registerError = '请输入邮箱';
      return false;
    }
    const emailRegex = /^[^\s@]+@[^\s@]+\.[^\s@]+$/;
    if (!emailRegex.test(this.email)) {
      this.registerError = '请输入有效的邮箱地址';
      return false;
    }
    if (!this.password.trim()) {
      this.registerError = '请输入密码';
      return false;
    }
    if (this.password.length < 6) {
      this.registerError = '密码长度至少6位';
      return false;
    }
    return true;
  }

  private async handleRegister() {
    if (!this.validateInputs()) {
      return;
    }
    this.isLoading = true;
    this.registerError = '';
    try {
      const registerData: SimpleRegisterRequest = {
        username: this.username,
        password: this.password,
        email: this.email
      };
      const res = await request('/api/auth/register', http.RequestMethod.POST, registerData);
      if (res.success) {
        AlertDialog.show({
          title: '注册成功',
          message: '恭喜您注册成功！现在可以登录了。',
          confirm: {
            value: '确认',
            action: () => {
              router.back();
            }
          }
        });
      } else {
        this.registerError = res.message || '注册失败';
      }
    } catch (error) {
      this.registerError = '网络错误或服务器异常';
    } finally {
      this.isLoading = false;
    }
  }

  private navigateToLogin() {
    router.back();
  }

  build() {
    Stack() {
      Column() {
        // 顶部导航栏
        Row() {
          Button() {
            Image($r('app.media.ic_public_back'))
              .width(24)
              .height(24)
          }
          .width(40)
          .height(40)
          .backgroundColor('transparent')
          .onClick(() => {
            this.navigateToLogin();
          })

          Text('注册账户')
            .fontSize(18)
            .fontWeight(FontWeight.Medium)
            .fontColor('#333333')
            .layoutWeight(1)
            .textAlign(TextAlign.Center)

          Blank()
            .width(40)
        }
        .width('100%')
        .height(56)
        .padding({ left: 16, right: 16 })
        .backgroundColor(Color.White)
        .border({ width: { bottom: 1 }, color: '#E5E5E5' })

        // 注册表单
        Scroll() {
          Column() {
            // 欢迎文本
            Column() {
              Text('创建您的账户')
                .fontSize(24)
                .fontWeight(FontWeight.Bold)
                .fontColor('#333333')
                .margin({ top: 40, bottom: 8 })
              
              Text('请填写以下信息完成注册')
                .fontSize(14)
                .fontColor('#666666')
                .margin({ bottom: 40 })
            }
            .width('100%')
            .alignItems(HorizontalAlign.Center)

            // 用户名输入框
            Column() {
              Text('用户名')
                .fontSize(14)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ placeholder: '请输入用户名（至少3个字符）', text: this.username })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.username = value;
                  this.registerError = '';
                })
            }
            .width('100%')
            .margin({ bottom: 20 })

            // 邮箱输入框
            Column() {
              Text('邮箱')
                .fontSize(14)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ placeholder: '请输入邮箱地址', text: this.email })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.email = value;
                  this.registerError = '';
                })
            }
            .width('100%')
            .margin({ bottom: 20 })

            // 密码输入框
            Column() {
              Text('密码')
                .fontSize(14)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ placeholder: '请输入密码（至少6位）', text: this.password })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.password = value;
                  this.registerError = '';
                })
                .type(InputType.Password)
            }
            .width('100%')
            .margin({ bottom: 20 })

            // 错误信息
            if (this.registerError) {
              Text(this.registerError)
                .fontSize(14)
                .fontColor('#FF3B30')
                .margin({ bottom: 20 })
                .textAlign(TextAlign.Center)
                .width('100%')
            }

            // 注册按钮
            Button(this.isLoading ? '注册中...' : '注册')
              .width('100%')
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor(this.isLoading ? '#CCCCCC' : '#007AFF')
              .borderRadius(8)
              .onClick(() => {
                if (!this.isLoading) {
                  this.handleRegister();
                }
              })
              .margin({ bottom: 20 })

            // 返回登录链接
            Row() {
              Text('已有账户？')
                .fontSize(14)
                .fontColor('#666666')
              Text('立即登录')
                .fontSize(14)
                .fontColor('#007AFF')
                .fontWeight(FontWeight.Medium)
                .onClick(() => {
                  this.navigateToLogin();
                })
            }
            .margin({ bottom: 40 })
          }
          .width('100%')
          .padding(20)
        }
        .scrollBar(BarState.Off)
        .edgeEffect(EdgeEffect.Fade)
        .layoutWeight(1)
      }
      .width('100%')
      .height('100%')
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }
}

export default RegisterPage; 