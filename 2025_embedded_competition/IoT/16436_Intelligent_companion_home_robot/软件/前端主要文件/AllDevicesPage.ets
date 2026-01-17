import router from '@ohos.router';
import { getUserDevices, Device } from '../common/api';

const ROOMS: string[] = ['卧室', '客厅', '厨房'];

@Entry
@Component
struct AllDevicesPage {
  @State isLoggedIn: boolean = false;
  @State isLoading: boolean = true;
  @State devices: Device[] = [];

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
      if (res.success && res.data && Array.isArray(res.data.devices)) {
        this.devices = res.data.devices;
      } else {
        this.devices = [];
      }
    } catch (error) {
      this.devices = [];
    } finally {
      this.isLoading = false;
    }
  }

  private goBack() {
    router.back();
  }

  private addDevice() {
    router.pushUrl({ url: 'pages/AddDevicePage' });
  }

  @Builder
  renderRoomDevicesBuilder(room: string) {
    if (this.devices.filter((d: Device) => d.room === room).length === 0) {
      Text('暂无设备')
        .fontSize(14)
        .fontColor('#999999')
        .margin({ bottom: 16 });
    } else {
      ForEach(this.devices.filter((d: Device) => d.room === room), (device: Device) => {
        Row() {
          Text(device.name)
            .fontSize(16)
            .fontColor('#333333')
            .margin({ right: 12 })
          Text(device.type)
            .fontSize(14)
            .fontColor('#666666')
        }
        .width('100%')
        .padding(12)
        .backgroundColor(Color.White)
        .borderRadius(8)
        .margin({ bottom: 8 })
      });
    }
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

          Text('全部设备')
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

        // 主体内容
        if (!this.isLoggedIn) {
          Column() {
            Text('请先登录后查看全部设备')
              .fontSize(18)
              .fontColor('#333333')
              .margin({ top: 100, bottom: 20 })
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
        } else if (this.isLoading) {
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
        } else {
          // 分组显示卧室、客厅、厨房
          ForEach(ROOMS, (room: string) => {
            Column() {
              Text(room)
                .fontSize(18)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .margin({ top: 24, bottom: 8 })
                .onClick(() => {
                  router.pushUrl({ url: `pages/${room === '卧室' ? 'BedroomPage' : room === '客厅' ? 'LivingRoomPage' : 'KitchenPage'}` });
                })
              this.renderRoomDevicesBuilder(room)
            }
            .width('100%')
            .padding({ left: 16, right: 16 })
          })
        }
      }
      .width('100%')
      .height('100%')
      .backgroundColor('#F5F5F5')
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }
}

export default AllDevicesPage; 