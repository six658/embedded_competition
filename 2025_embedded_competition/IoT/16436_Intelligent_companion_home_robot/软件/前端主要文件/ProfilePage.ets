import router from '@ohos.router';
import preferences from '@ohos.data.preferences';
import { request, LoginRequest, LoginResponse } from '../common/api';
import http from '@ohos.net.http';

interface SimpleLoginRequest {
  email: string;
  password: string;
}

@Entry
@Component
struct ProfilePage {
  @State username: string = '';
  @State email: string = '';
  @State password: string = '';
  @State isLoading: boolean = false;
  @State showPassword: boolean = false;
  @State rememberMe: boolean = false;
  @State loginError: string = '';

  private storage: preferences.Preferences | null = null;

  aboutToAppear() {
    this.initStorage();
    this.loadSavedCredentials();
  }

  async initStorage() {
    try {
      const context = getContext(this);
      this.storage = await preferences.getPreferences(context, 'user_preferences');
    } catch (error) {
      console.error('初始化存储失败:', error);
    }
  }

  async loadSavedCredentials() {
    if (this.storage) {
      try {
        const savedUsername = await this.storage.get('username', '');
        const savedRememberMe = await this.storage.get('rememberMe', false);
        
        if (savedRememberMe && savedUsername) {
          this.username = savedUsername as string;
          this.rememberMe = savedRememberMe as boolean;
        }
      } catch (error) {
        console.error('加载保存的凭据失败:', error);
      }
    }
  }

  async saveCredentials() {
    if (this.storage) {
      try {
        if (this.rememberMe) {
          await this.storage.put('username', this.username);
          await this.storage.put('rememberMe', true);
        } else {
          await this.storage.delete('username');
          await this.storage.put('rememberMe', false);
        }
        await this.storage.flush();
      } catch (error) {
        console.error('保存凭据失败:', error);
      }
    }
  }

  private validateInputs(): boolean {
    if (!this.email.trim()) {
      this.loginError = '请输入邮箱';
      return false;
    }
    // 简单邮箱格式校验
    const emailRegex = /^[^\s@]+@[^\s@]+\.[^\s@]+$/;
    if (!emailRegex.test(this.email)) {
      this.loginError = '邮箱格式不正确';
      return false;
    }
    if (!this.password.trim()) {
      this.loginError = '请输入密码';
      return false;
    }
    if (this.password.length < 6) {
      this.loginError = '密码长度至少6位';
      return false;
    }
    return true;
  }

  private async handleLogin() {
    if (!this.validateInputs()) {
      return;
    }
    this.isLoading = true;
    this.loginError = '';
    try {
      const loginData: SimpleLoginRequest = {
        email: this.email,
        password: this.password
      };
      const res = await request<LoginResponse>('/api/auth/login', http.RequestMethod.POST, loginData);
      console.info('登录返回：', JSON.stringify(res));
      if (res.data && res.data.token) {
        AppStorage.setOrCreate('token', res.data.token);
        await this.saveCredentials();
        // 登录成功后跳转到个人中心页面
        router.replaceUrl({ url: 'pages/UserProfilePage' });
      } else {
        // 根据后端返回的错误信息显示不同的提示
        if (res.message?.includes('不存在') || res.message?.includes('未注册')) {
          this.loginError = '该账号未注册，请先注册';
        } else if (res.message?.includes('密码') || res.message?.includes('错误')) {
          this.loginError = '账号或密码错误';
        } else {
          this.loginError = res.message || '登录失败';
        }
      }
    } catch (error) {
      console.error('登录错误:', error);
      this.loginError = '网络错误或服务器异常';
    } finally {
      this.isLoading = false;
    }
  }

  private navigateToRegister() {
    router.pushUrl({
      url: 'pages/RegisterPage'
    });
  }

  build() {
    Stack() {
      Scroll() {
        Column() {
          // 顶部装饰
          Column() {
            Image($r('app.media.ic_public_user'))
              .width(80)
              .height(80)
              .margin({ top: 60, bottom: 20 })
            
            Text('欢迎回来')
              .fontSize(28)
              .fontWeight(FontWeight.Bold)
              .fontColor('#333333')
            
            Text('请登录您的账户')
              .fontSize(16)
              .fontColor('#666666')
              .margin({ top: 8, bottom: 40 })
          }
          .width('100%')
          .alignItems(HorizontalAlign.Center)

          // 登录表单
          Column() {
            // 用户名输入框
            Column() {
              Text('用户名')
                .fontSize(14)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              
              TextInput({ placeholder: '请输入用户名', text: this.username })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.username = value;
                  this.loginError = '';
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
              
              TextInput({ placeholder: '请输入邮箱', text: this.email })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.email = value;
                  this.loginError = '';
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
              
              Row() {
                TextInput({ 
                  placeholder: '请输入密码', 
                  text: this.password
                })
                  .type(this.showPassword ? InputType.Normal : InputType.Password)
                  .width('85%')
                  .height(50)
                  .fontSize(16)
                  .backgroundColor('#F5F5F5')
                  .borderRadius(8)
                  .padding({ left: 16, right: 16 })
                  .onChange((value: string) => {
                    this.password = value;
                    this.loginError = '';
                  })
                Button() {
                  Image(this.showPassword ? $r('app.media.ic_public_eye_off') : $r('app.media.ic_public_eye'))
                    .width(20)
                    .height(20)
                }
                .width(50)
                .height(50)
                .backgroundColor('transparent')
                .borderRadius(8)
                .margin({ left: 0 })
                .onClick(() => {
                  this.showPassword = !this.showPassword;
                })
              }
              .width('100%')
            }
            .width('100%')
            .margin({ bottom: 20 })

            // 记住我和忘记密码
            Row() {
              Row() {
                Checkbox()
                  .select(this.rememberMe)
                  .onChange((value: boolean) => {
                    this.rememberMe = value;
                  })
                
                Text('记住我')
                  .fontSize(14)
                  .fontColor('#666666')
                  .margin({ left: 8 })
              }
              
              Text('忘记密码？')
                .fontSize(14)
                .fontColor('#007AFF')
                .onClick(() => {
                  // 跳转到忘记密码页面
                  console.info('跳转到忘记密码页面');
                })
            }
            .width('100%')
            .justifyContent(FlexAlign.SpaceBetween)
            .margin({ bottom: 20 })

            // 错误信息
            if (this.loginError) {
              Text(this.loginError)
                .fontSize(14)
                .fontColor('#FF3B30')
                .margin({ bottom: 20 })
                .textAlign(TextAlign.Center)
                .width('100%')
            }

            // 登录按钮
            Button(this.isLoading ? '登录中...' : '登录')
              .width('100%')
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor(this.isLoading ? '#CCCCCC' : '#007AFF')
              .borderRadius(8)
              .onClick(() => {
                if (!this.isLoading) {
                  this.handleLogin();
                }
              })
              .margin({ bottom: 20 })

            // 注册链接
            Row() {
              Text('还没有账户？')
                .fontSize(14)
                .fontColor('#666666')
              
              Text('立即注册')
                .fontSize(14)
                .fontColor('#007AFF')
                .fontWeight(FontWeight.Medium)
                .onClick(() => {
                  this.navigateToRegister();
                })
            }
            .margin({ bottom: 20 })

            // 其他登录方式
            Column() {
              Row() {
                Divider()
                  .width('30%')
                  .color('#E5E5E5')
                
                Text('其他登录方式')
                  .fontSize(14)
                  .fontColor('#999999')
                  .margin({ left: 16, right: 16 })
                
                Divider()
                  .width('30%')
                  .color('#E5E5E5')
              }
              .width('100%')
              .justifyContent(FlexAlign.Center)
              .margin({ bottom: 20 })

              Row() {
                Button() {
                  Image($r('app.media.ic_public_wechat'))
                    .width(24)
                    .height(24)
                }
                .width(50)
                .height(50)
                .backgroundColor('#07C160')
                .borderRadius(25)
                .margin({ right: 20 })
                .onClick(() => {
                  console.info('微信登录');
                })

                Button() {
                  Image($r('app.media.ic_public_qq2'))
                    .width(24)
                    .height(24)
                }
                .width(50)
                .height(50)
                .backgroundColor('#12B7F5')
                .borderRadius(25)
                .margin({ right: 20 })
                .onClick(() => {
                  console.info('QQ登录');
                })

                Button() {
                  Image($r('app.media.ic_public_weibo'))
                    .width(24)
                    .height(24)
                }
                .width(50)
                .height(50)
                .backgroundColor('#E6162D')
                .borderRadius(25)
                .onClick(() => {
                  console.info('微博登录');
                })
              }
              .justifyContent(FlexAlign.Center)
            }
          }
          .width('90%')
          .padding(20)
        }
        .width('100%')
        .padding({ left: 20, right: 20 })
      }
      .scrollBar(BarState.Off)
      .edgeEffect(EdgeEffect.Fade)
      .width('100%')
      .height('100%')
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }
}

export default ProfilePage;