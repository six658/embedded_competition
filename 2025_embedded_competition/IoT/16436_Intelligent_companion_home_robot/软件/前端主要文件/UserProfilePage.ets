import router from '@ohos.router';
import { User } from '../common/types';
import { getUserDevices, UserDevicesResponse } from '../common/api';

@Entry
@Component
struct UserProfilePage {
  @State userInfo: User | null = null;
  @State deviceCount: number = 0;
  @State onlineDeviceCount: number = 0;
  @State isLoading: boolean = true;

  aboutToAppear() {
    this.loadUserInfo();
    this.loadUserDevices();
  }

  private loadUserInfo() {
    // 从AppStorage获取用户信息
    const token = AppStorage.get('token') as string;
    if (token) {
      // 这里可以从token解析用户信息或从本地存储获取
      this.userInfo = {
        id: '1',
        username: '用户',
        email: 'user@example.com'
      };
    }
  }

  private async loadUserDevices() {
    try {
      const res = await getUserDevices();
      if (res.success && res.data) {
        this.deviceCount = res.data.totalCount;
        this.onlineDeviceCount = res.data.onlineCount;
      } else {
        this.deviceCount = 0;
        this.onlineDeviceCount = 0;
      }
    } catch (error) {
      console.error('获取设备信息失败:', error);
      this.deviceCount = 0;
      this.onlineDeviceCount = 0;
    } finally {
      this.isLoading = false;
    }
  }

  private logout() {
    // 清除登录状态
    AppStorage.delete('token');
    // 跳转到登录页
    router.replaceUrl({ url: 'pages/ProfilePage' });
  }

  private goToHome() {
    router.replaceUrl({ url: 'pages/Index' });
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
            this.goToHome();
          })

          Text('个人中心')
            .fontSize(18)
            .fontWeight(FontWeight.Medium)
            .fontColor('#333333')
            .layoutWeight(1)
            .textAlign(TextAlign.Center)

          Button() {
            Image($r('app.media.ic_public_settings'))
              .width(24)
              .height(24)
          }
          .width(40)
          .height(40)
          .backgroundColor('transparent')
          .onClick(() => {
            console.info('设置');
          })
        }
        .width('100%')
        .height(56)
        .padding({ left: 16, right: 16 })
        .backgroundColor(Color.White)
        .border({ width: { bottom: 1 }, color: '#E5E5E5' })

        // 用户信息区域
        Scroll() {
          Column() {
            // 用户头像和信息
            Column() {
              Image($r('app.media.ic_public_user'))
                .width(80)
                .height(80)
                .borderRadius(40)
                .margin({ top: 40, bottom: 20 })
              
              Text(this.userInfo?.username || '用户')
                .fontSize(24)
                .fontWeight(FontWeight.Bold)
                .fontColor('#333333')
                .margin({ bottom: 8 })
              
              Text(this.userInfo?.email || 'user@example.com')
                .fontSize(16)
                .fontColor('#666666')
                .margin({ bottom: 40 })
            }
            .width('100%')
            .alignItems(HorizontalAlign.Center)

            // 设备统计卡片
            Column() {
              Text('我的设备')
                .fontSize(18)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 16 })

              Row() {
                Column() {
                  Text((this.deviceCount ?? 0).toString())
                    .fontSize(32)
                    .fontWeight(FontWeight.Bold)
                    .fontColor('#007AFF')
                  
                  Text('已绑定设备')
                    .fontSize(14)
                    .fontColor('#666666')
                    .margin({ top: 4 })
                }
                .layoutWeight(1)
                .alignItems(HorizontalAlign.Center)

                Divider()
                  .width(1)
                  .height(60)
                  .color('#E5E5E5')
                  .vertical(true)

                Column() {
                  Text((this.onlineDeviceCount ?? 0).toString())
                    .fontSize(32)
                    .fontWeight(FontWeight.Bold)
                    .fontColor('#28A745')
                  
                  Text('在线设备')
                    .fontSize(14)
                    .fontColor('#666666')
                    .margin({ top: 4 })
                }
                .layoutWeight(1)
                .alignItems(HorizontalAlign.Center)
              }
              .width('100%')
              .padding(20)
              .backgroundColor(Color.White)
              .borderRadius(12)
              .shadow({
                radius: 8,
                color: '#00000010',
                offsetX: 0,
                offsetY: 2
              })
            }
            .width('100%')
            .margin({ bottom: 30 })

            // 功能菜单
            Column() {
              // 设备管理
              Row() {
                Row() {
                  Image($r('app.media.shebei'))
                    .width(24)
                    .height(24)
                    .margin({ right: 12 })
                  
                  Text('设备管理')
                    .fontSize(16)
                    .fontColor('#333333')
                }
                
                Image($r('app.media.ic_public_back'))
                  .width(16)
                  .height(16)
                  .rotate({ angle: 180 })
              }
              .width('100%')
              .justifyContent(FlexAlign.SpaceBetween)
              .padding(16)
              .backgroundColor(Color.White)
              .borderRadius(8)
              .margin({ bottom: 12 })
              .onClick(() => {
                console.info('设备管理');
              })

              // 添加设备
              Row() {
                Row() {
                  Image($r('app.media.jiahao'))
                    .width(24)
                    .height(24)
                    .margin({ right: 12 })
                  
                  Text('添加设备')
                    .fontSize(16)
                    .fontColor('#333333')
                }
                
                Image($r('app.media.ic_public_back'))
                  .width(16)
                  .height(16)
                  .rotate({ angle: 180 })
              }
              .width('100%')
              .justifyContent(FlexAlign.SpaceBetween)
              .padding(16)
              .backgroundColor(Color.White)
              .borderRadius(8)
              .margin({ bottom: 12 })
              .onClick(() => {
                router.pushUrl({ url: 'pages/AddDevicePage' });
              })

              // 账户设置
              Row() {
                Row() {
                  Image($r('app.media.zhanghushezhi'))
                    .width(24)
                    .height(24)
                    .margin({ right: 12 })
                  
                  Text('账户设置')
                    .fontSize(16)
                    .fontColor('#333333')
                }
                
                Image($r('app.media.ic_public_back'))
                  .width(16)
                  .height(16)
                  .rotate({ angle: 180 })
              }
              .width('100%')
              .justifyContent(FlexAlign.SpaceBetween)
              .padding(16)
              .backgroundColor(Color.White)
              .borderRadius(8)
              .margin({ bottom: 12 })
              .onClick(() => {
                console.info('账户设置');
              })

              // 帮助与反馈
              Row() {
                Row() {
                  Image($r('app.media.bangzhuyufankui'))
                    .width(24)
                    .height(24)
                    .margin({ right: 12 })
                  
                  Text('帮助与反馈')
                    .fontSize(16)
                    .fontColor('#333333')
                }
                
                Image($r('app.media.ic_public_back'))
                  .width(16)
                  .height(16)
                  .rotate({ angle: 180 })
              }
              .width('100%')
              .justifyContent(FlexAlign.SpaceBetween)
              .padding(16)
              .backgroundColor(Color.White)
              .borderRadius(8)
              .margin({ bottom: 12 })
              .onClick(() => {
                console.info('帮助与反馈');
              })
            }
            .width('100%')
            .margin({ bottom: 40 })

            // 退出登录按钮
            Button('退出登录')
              .width('100%')
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor('#FF3B30')
              .borderRadius(8)
              .onClick(() => {
                this.logout();
              })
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
    .backgroundColor('#F5F5F5')
  }
}

export default UserProfilePage; 