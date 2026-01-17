import router from '@ohos.router';
import { Device } from '../common/api';
import { getUserDevices } from '../common/api';

@Entry
@Component
struct LivingRoomPage {
  @State devices: Device[] = [];
  @State isLoading: boolean = true;
  @State isLoggedIn: boolean = false;

  aboutToAppear() {
    this.checkLoginStatus();
    this.loadDevices();
  }

  private checkLoginStatus() {
    const token = AppStorage.get('token') as string;
    this.isLoggedIn = !!token;
  }

  private async loadDevices() {
    if (!this.isLoggedIn) {
      this.isLoading = false;
      return;
    }

    try {
      const res = await getUserDevices();
      if (res.success && res.data) {
        // 过滤出客厅的设备
        this.devices = res.data.devices.filter(device => device.room === '客厅');
      }
    } catch (error) {
      console.error('获取客厅设备失败:', error);
    } finally {
      this.isLoading = false;
    }
  }

  private goBack() {
    router.back();
  }

  private addDevice() {
    if (!this.isLoggedIn) {
      // 提示用户先登录
      AlertDialog.show({
        title: '提示',
        message: '请先登录后再添加设备',
        confirm: {
          value: '去登录',
          action: () => {
            router.pushUrl({ url: 'pages/ProfilePage' });
          }
        },
        cancel: () => {}
      });
      return;
    }
    router.pushUrl({ url: 'pages/AddDevicePage' });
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
            this.goBack();
          })

          Text('客厅')
            .fontSize(18)
            .fontWeight(FontWeight.Medium)
            .fontColor('#333333')
            .layoutWeight(1)
            .textAlign(TextAlign.Center)

          Button() {
            Image($r('app.media.jiahao'))
              .width(24)
              .height(24)
          }
          .width(40)
          .height(40)
          .backgroundColor('transparent')
          .onClick(() => {
            this.addDevice();
          })
        }
        .width('100%')
        .height(56)
        .padding({ left: 16, right: 16 })
        .backgroundColor(Color.White)
        .border({ width: { bottom: 1 }, color: '#E5E5E5' })

        // 主体内容
        if (this.isLoading) {
          Column() {
            LoadingProgress()
              .width(50)
              .height(50)
              .margin({ top: 100 })
            Text('加载中...')
              .fontSize(16)
              .fontColor('#666666')
              .margin({ top: 16 })
          }
          .width('100%')
          .layoutWeight(1)
        } else if (!this.isLoggedIn) {
          // 未登录状态
          Column() {
            Image($r('app.media.shebei'))
              .width(80)
              .height(80)
              .margin({ top: 100, bottom: 20 })
            
            Text('请先登录')
              .fontSize(20)
              .fontWeight(FontWeight.Medium)
              .fontColor('#333333')
              .margin({ bottom: 12 })
            
            Text('登录后可以查看和管理您的客厅设备')
              .fontSize(14)
              .fontColor('#666666')
              .textAlign(TextAlign.Center)
              .margin({ bottom: 40 })
            
            Button('去登录')
              .width(200)
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor('#007AFF')
              .borderRadius(8)
              .onClick(() => {
                router.pushUrl({ url: 'pages/ProfilePage' });
              })
          }
          .width('100%')
          .layoutWeight(1)
        } else if (this.devices.length === 0) {
          // 已登录但无设备
          Column() {
            Image($r('app.media.shebei'))
              .width(80)
              .height(80)
              .margin({ top: 100, bottom: 20 })
            
            Text('暂无设备')
              .fontSize(20)
              .fontWeight(FontWeight.Medium)
              .fontColor('#333333')
              .margin({ bottom: 12 })
            
            Text('点击右上角添加按钮来添加客厅设备')
              .fontSize(14)
              .fontColor('#666666')
              .textAlign(TextAlign.Center)
              .margin({ bottom: 40 })
            
            Button('添加设备')
              .width(200)
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor('#007AFF')
              .borderRadius(8)
              .onClick(() => {
                this.addDevice();
              })
          }
          .width('100%')
          .layoutWeight(1)
        } else {
          // 显示设备列表
          Scroll() {
            Column() {
              ForEach(this.devices, (device: Device) => {
                Row() {
                  Column() {
                    Text(device.name)
                      .fontSize(16)
                      .fontWeight(FontWeight.Medium)
                      .fontColor('#333333')
                      .margin({ bottom: 4 })
                    
                    Text(device.type)
                      .fontSize(14)
                      .fontColor('#666666')
                  }
                  .layoutWeight(1)
                  .alignSelf(ItemAlign.Start)
                  
                  Column() {
                    Text(device.status === 'online' ? '在线' : '离线')
                      .fontSize(12)
                      .fontColor(device.status === 'online' ? '#28A745' : '#FF3B30')
                      .margin({ bottom: 4 })
                    
                    Text(device.state === 'on' ? '开启' : '关闭')
                      .fontSize(12)
                      .fontColor(device.state === 'on' ? '#007AFF' : '#666666')
                  }
                  .alignSelf(ItemAlign.End)
                }
                .width('100%')
                .padding(16)
                .backgroundColor(Color.White)
                .borderRadius(8)
                .margin({ bottom: 12 })
                .onClick(() => {
                  // 点击设备可以进入设备详情页
                  console.info('点击设备:', device.name);
                })
              })
            }
            .width('100%')
            .padding(20)
          }
          .scrollBar(BarState.Off)
          .edgeEffect(EdgeEffect.Fade)
          .layoutWeight(1)
        }
      }
      .width('100%')
      .height('100%')
    }
    .width('100%')
    .height('100%')
    .backgroundColor('#F5F5F5')
  }
}

export default LivingRoomPage; 