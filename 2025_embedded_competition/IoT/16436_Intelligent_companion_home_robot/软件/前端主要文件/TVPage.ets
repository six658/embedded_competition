import router from '@ohos.router';

@Entry
@Component
struct TVPage {
  @State volume: number = 50;
  @State channel: number = 1;
  @State isOn: boolean = false;

  build() {
    Column() {
      // 顶部导航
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
          router.back();
        })

        Text('电视控制')
          .fontSize(20)
          .fontWeight(FontWeight.Bold)
          .layoutWeight(1)
          .textAlign(TextAlign.Center)

        Blank()
          .width(40)
      }
      .width('100%')
      .padding({ left: 20, right: 20, top: 60, bottom: 20 })

      // 主要内容
      Column() {
        // 电视图标
        Image($r('app.media.jiajukongzhi_dianshi'))
          .width(120)
          .height(120)
          .fillColor(this.isOn ? '#4CAF50' : '#9E9E9E')
          .margin({ top: 60, bottom: 40 })

        // 开关状态
        Text(this.isOn ? '已开启' : '已关闭')
          .fontSize(24)
          .fontWeight(FontWeight.Bold)
          .fontColor(this.isOn ? '#4CAF50' : '#9E9E9E')
          .margin({ bottom: 40 })

        // 开关按钮
        Toggle({ type: ToggleType.Switch, isOn: this.isOn })
          .onChange((isOn: boolean) => {
            this.isOn = isOn;
          })
          .margin({ bottom: 40 })

        // 控制选项
        if (this.isOn) {
          Column() {
            // 频道控制
            Row() {
              Button('-')
                .width(50)
                .height(50)
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .backgroundColor('#F5F5F5')
                .borderRadius(25)
                .onClick(() => {
                  if (this.channel > 1) this.channel--;
                })
              
              Text(`频道 ${this.channel}`)
                .fontSize(18)
                .fontWeight(FontWeight.Medium)
                .margin({ left: 20, right: 20 })
              
              Button('+')
                .width(50)
                .height(50)
                .fontSize(20)
                .fontWeight(FontWeight.Bold)
                .backgroundColor('#F5F5F5')
                .borderRadius(25)
                .onClick(() => {
                  if (this.channel < 99) this.channel++;
                })
            }
            .width('100%')
            .justifyContent(FlexAlign.Center)
            .margin({ bottom: 30 })

            // 音量控制
            Column() {
              Text(`音量: ${this.volume}%`)
                .fontSize(18)
                .fontWeight(FontWeight.Medium)
                .margin({ bottom: 20 })

              Slider({
                value: this.volume,
                min: 0,
                max: 100,
                step: 1
              })
                .width('80%')
                .onChange((value: number) => {
                  this.volume = value;
                })
            }
            .width('100%')
          }
          .width('100%')
          .margin({ top: 20 })
        }
      }
      .width('100%')
      .layoutWeight(1)
      .justifyContent(FlexAlign.Center)
    }
    .width('100%')
    .height('100%')
    .backgroundColor(Color.White)
  }
}

export default TVPage; 