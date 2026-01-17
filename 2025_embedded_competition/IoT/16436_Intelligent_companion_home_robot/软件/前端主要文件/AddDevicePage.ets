// ets/pages/AddDevicePage.ets
import router from '@ohos.router';
import promptAction from '@ohos.promptAction';
import { addDevice, AddDeviceRequest, getRooms } from '../common/api';
import http from '@ohos.net.http';

// 设备类型定义
interface DeviceType {
  id: string;
  name: string;
  icon: string;
}

interface Room {
  _id: string;
  name: string;
}

interface SelectOption {
  value: string;
  label: string;
}

@Entry
@Component
struct AddDevicePage {
  @State deviceName: string = '';
  @State selectedDeviceType: string = 'light';
  @State deviceModel: string = '';
  @State deviceManufacturer: string = '';
  @State deviceUniqueId: string = '';
  @State selectedRoomId: string = '';
  @State isLoading: boolean = false;
  @State errorMessage: string = '';
  @State rooms: Room[] = [];

  private deviceTypes: DeviceType[] = [
    { id: 'light', name: '智能灯泡', icon: '💡' },
    { id: 'switch', name: '开关', icon: '🔘' },
    { id: 'sensor', name: '传感器', icon: '🛰️' },
    { id: 'thermostat', name: '温控器', icon: '🌡️' },
    { id: 'camera', name: '摄像头', icon: '📷' },
    { id: 'door_lock', name: '门锁', icon: '🔒' },
    { id: 'curtain', name: '窗帘', icon: '🪟' },
    { id: 'fan', name: '风扇', icon: '🌪️' },
    { id: 'tv', name: '电视', icon: '📺' },
    { id: 'speaker', name: '音箱', icon: '🔊' },
    { id: 'other', name: '其他', icon: '❓' }
  ];

  aboutToAppear() {
    this.fetchRooms();
  }

  private async fetchRooms() {
    try {
      const res = await getRooms();
      if (res.success && res.data && Array.isArray(res.data)) {
        this.rooms = res.data;
        if (this.rooms.length > 0) {
          this.selectedRoomId = this.rooms[0]._id;
        }
      } else {
        this.rooms = [];
      }
    } catch (error) {
      this.rooms = [];
      this.errorMessage = '房间列表加载失败';
    }
  }

  private validateInputs(): boolean {
    if (!this.deviceName.trim()) {
      this.errorMessage = '请输入设备名称';
      return false;
    }
    if (!this.selectedDeviceType) {
      this.errorMessage = '请选择设备类型';
      return false;
    }
    if (!this.deviceModel.trim()) {
      this.errorMessage = '请输入设备型号';
      return false;
    }
    if (!this.deviceManufacturer.trim()) {
      this.errorMessage = '请输入制造商';
      return false;
    }
    if (!this.deviceUniqueId.trim()) {
      this.errorMessage = '请输入设备唯一ID';
      return false;
    }
    if (!this.selectedRoomId) {
      this.errorMessage = '请选择房间';
      return false;
    }
    return true;
  }

  private async addDevice() {
    if (!this.validateInputs()) {
      return;
    }
    this.isLoading = true;
    this.errorMessage = '';
    try {
      const deviceData = new AddDeviceRequest();
      deviceData.name = this.deviceName;
      deviceData.type = this.selectedDeviceType;
      deviceData.model = this.deviceModel;
      deviceData.manufacturer = this.deviceManufacturer;
      deviceData.deviceId = this.deviceUniqueId;
      deviceData.room = this.selectedRoomId;
      const res = await addDevice(deviceData);
      if (res.success) {
        promptAction.showToast({ message: '设备添加成功！' });
        router.back();
      } else {
        this.errorMessage = res.message || '添加设备失败';
      }
    } catch (error) {
      console.error('添加设备错误:', error);
      this.errorMessage = '网络错误，请稍后重试';
    } finally {
      this.isLoading = false;
    }
  }

  private goBack() {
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
            this.goBack();
          })

          Text('添加设备')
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
        Scroll() {
          Column() {
            // 设备名称输入
            Column() {
              Text('设备名称')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ 
                placeholder: '请输入设备名称', 
                text: this.deviceName 
              })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.deviceName = value;
                  this.errorMessage = '';
                })
            }
            .width('100%')
            .margin({ bottom: 16 })

            // 设备类型选择
            Column() {
              Text('设备类型')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 16 })
              Grid() {
                ForEach(this.deviceTypes, (deviceType: DeviceType) => {
                  GridItem() {
                    Column() {
                      Text(deviceType.icon)
                        .fontSize(32)
                        .margin({ bottom: 8 })
                      Text(deviceType.name)
                        .fontSize(14)
                        .fontColor('#333333')
                    }
                    .width('100%')
                    .height(80)
                    .backgroundColor(this.selectedDeviceType === deviceType.id ? '#E3F2FD' : '#F5F5F5')
                    .borderRadius(8)
                    .border({
                      width: this.selectedDeviceType === deviceType.id ? 2 : 0,
                      color: '#007AFF'
                    })
                    .onClick(() => {
                      this.selectedDeviceType = deviceType.id;
                    })
                  }
                })
              }
              .columnsTemplate('1fr 1fr 1fr')
              .columnsGap(12)
              .rowsGap(12)
            }
            .width('100%')
            .margin({ bottom: 16 })

            // 设备型号输入
            Column() {
              Text('设备型号')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ 
                placeholder: '请输入设备型号', 
                text: this.deviceModel 
              })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.deviceModel = value;
                  this.errorMessage = '';
                })
            }
            .width('100%')
            .margin({ bottom: 16 })

            // 制造商输入
            Column() {
              Text('制造商')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ 
                placeholder: '请输入制造商', 
                text: this.deviceManufacturer 
              })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.deviceManufacturer = value;
                  this.errorMessage = '';
                })
            }
            .width('100%')
            .margin({ bottom: 16 })

            // 设备唯一ID输入
            Column() {
              Text('设备唯一ID')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 8 })
              TextInput({ 
                placeholder: '请输入设备唯一ID', 
                text: this.deviceUniqueId 
              })
                .width('100%')
                .height(50)
                .fontSize(16)
                .backgroundColor('#F5F5F5')
                .borderRadius(8)
                .padding({ left: 16, right: 16 })
                .onChange((value: string) => {
                  this.deviceUniqueId = value;
                  this.errorMessage = '';
                })
            }
            .width('100%')
            .margin({ bottom: 16 })

            // 房间选择
            Column() {
              Text('选择房间')
                .fontSize(16)
                .fontWeight(FontWeight.Medium)
                .fontColor('#333333')
                .alignSelf(ItemAlign.Start)
                .margin({ bottom: 16 })
              ForEach(this.rooms, (room: Room) => {
                Row() {
                  Radio({ value: room._id, group: 'roomGroup' })
                    .checked(this.selectedRoomId === room._id)
                    .onChange((isChecked: boolean) => {
                      if (isChecked) {
                        this.selectedRoomId = room._id;
                      }
                    })
                  Text(room.name)
                    .fontSize(16)
                    .fontColor('#333333')
                    .margin({ left: 12 })
                }
                .width('100%')
                .padding(16)
                .backgroundColor(this.selectedRoomId === room._id ? '#F0F8FF' : Color.White)
                .borderRadius(8)
                .margin({ bottom: 8 })
                .onClick(() => {
                  this.selectedRoomId = room._id;
                })
              })
            }

            // 错误信息
            if (this.errorMessage) {
              Text(this.errorMessage)
                .fontSize(14)
                .fontColor('#FF3B30')
                .margin({ bottom: 20 })
                .textAlign(TextAlign.Center)
                .width('100%')
            }

            // 添加设备按钮
            Button(this.isLoading ? '添加中...' : '添加设备')
              .width('100%')
              .height(50)
              .fontSize(16)
              .fontWeight(FontWeight.Medium)
              .backgroundColor(this.isLoading ? '#CCCCCC' : '#007AFF')
              .borderRadius(8)
              .onClick(() => {
                if (!this.isLoading) {
                  this.addDevice();
                }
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
      .backgroundColor(Color.White)
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }
}

export default AddDevicePage;