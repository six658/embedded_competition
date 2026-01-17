import router from '@ohos.router';

@Entry
@Component
struct FanPage {
  @State speed: number = 2;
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

        Text('风扇控制')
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
        // 风扇图标
        Image($r('app.media.jiajukongzhi_dianfengshan'))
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

        // 风速控制
        if (this.isOn) {
          Column() {
            Text(`风速: ${this.speed}档`)
              .fontSize(18)
              .fontWeight(FontWeight.Medium)
              .margin({ bottom: 20 })

            Row() {
              ForEach([1, 2, 3], (level: number) => {
                Button(`${level}`)
                  .width(60)
                  .height(60)
                  .fontSize(18)
                  .fontWeight(FontWeight.Bold)
                  .backgroundColor(this.speed === level ? '#4CAF50' : '#F5F5F5')
                  .fontColor(this.speed === level ? Color.White : '#333333')
                  .borderRadius(30)
                  .margin({ right: 20 })
                  .onClick(() => {
                    this.speed = level;
                  })
              })
            }
            .width('100%')
            .justifyContent(FlexAlign.Center)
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

export default FanPage; 