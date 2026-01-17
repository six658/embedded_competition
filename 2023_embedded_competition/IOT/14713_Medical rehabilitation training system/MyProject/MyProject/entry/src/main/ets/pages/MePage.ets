import router from '@ohos.router'
import CommonConstants from '../common/constants/CommonConstants';
@Entry
@Component
export struct MePage {
  @State message: string = '我的'

  aboutToDisappear() {
    // clearTimeout(this.timeOutId);
    // this.timeOutId = null;
  }
  build() {
    Column() {
      Column() {
        Image($r('app.media.picture'))
          .width("45%")
          .height("22%")
          .offset({ x: "0vp", y: "35.66vp" })
          .objectFit(ImageFit.Fill)
        Row() {
          Text("请填写昵称")
            .width("100%")
            .height("100%")
            .offset({ x: "0px", y: "0" })
            .fontColor("#337559")
            .textAlign(TextAlign.Center)
            .fontSize("25fp")
            .fontWeight(FontWeight.Bold)
        }        
        .width("100%")
        .height("5%")
        .offset({ x: "0px", y: "116.17px" })
        .alignItems(VerticalAlign.Bottom)
        Column() {
          Row() {
            Text("个人资料")
              .width("50%")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .textAlign(TextAlign.Start)
              .fontSize("20fp")
              .fontWeight(FontWeight.Bold)
          }          
          .width("90%")
          .height("18%")
          .borderRadius("25vp")
          .backgroundColor("rgba(255,255,255,0.48)")
          .margin({ top: "0" })
          Row() {
            Text("历史数据")
              .width("50%")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .textAlign(TextAlign.Start)
              .fontSize("20fp")
              .fontWeight(FontWeight.Bold)
          }          
          .width("90%")
          .height("18%")
          .borderRadius("25vp")
          .backgroundColor("rgba(255,255,255,0.48)")
          .margin({ top: "5vp" })
          Row() {
            Text("设置")
              .width("50%")
              .height("100%")
              .fontColor("#337559")
              .margin({ left: "20vp" })
              .textAlign(TextAlign.Start)
              .fontSize("20fp")
              .fontWeight(FontWeight.Bold)
              .onClick(()=>{
                router.pushUrl({
                  url: CommonConstants.SET_URL
                })
                })
          }          
          .width("90%")
          .height("18%")
          .borderRadius("25vp")
          .backgroundColor("rgba(255,255,255,0.48)")
          .margin({ top: "5vp" })
        }        
        .width("100%")
        .height("40%")
        .offset({ x: "0px", y: "250.83px" })
        Button("退出登录")
          .width("155.11vp")
          .height("40.89vp")
          .offset({ x: "-0.11vp", y: "90.74vp" })
          .backgroundColor("#8cae61")
          .fontColor("#337559")
          .fontSize("18fp")
          .fontWeight(FontWeight.Bolder)
          .onClick(()=>{
            router.replaceUrl({ url: 'pages/Enter' });
          })
      }      
      .width("100%")
      .height("100%")
      .backgroundColor("#a2be80")
      .justifyContent(FlexAlign.Start)
    }    
    .width("100%")
    .height("100%")
  }
}