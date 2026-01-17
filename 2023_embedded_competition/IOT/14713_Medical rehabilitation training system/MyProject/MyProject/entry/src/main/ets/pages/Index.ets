import router from '@ohos.router';
@Entry
@Component
struct Index {
 
  @State message: string = 'Hello World'

  build() {
    Column() {
      Column() {
        Image($r('app.media.fengmian'))
          .width("375.29px")
          .height("366.83px")
          .offset({ x: "0px", y: "-404.58px" })
          .borderRadius("50vp")
          .margin({ top: "0", bottom: "0", left: "0", right: "0" })
          .padding({ top: "0", bottom: "0", left: "0", right: "0" })
        Text("医疗康复训练系统")
          .width("351.62vp")
          .height("117.21vp")
          .offset({ x: "0px", y: "-206.11px" })
          .fontColor("#337559")
          .textAlign(TextAlign.Center)
          .fontSize("40fp")
          .fontStyle(FontStyle.Normal)
          .fontWeight(600)
        Text("f20011401蔡思盈")
          .width("299.05vp")
          .height("50.46vp")
          .offset({ x: "0px", y: "59.31px" })
          .backgroundImageSize(ImageSize.Auto)
          .opacity(1)
          .fontColor("#337559")
          .textAlign(TextAlign.Center)
          .textOverflow({ overflow: TextOverflow.Clip })
          .fontSize("20fp")
          .fontStyle(FontStyle.Normal)
          .fontWeight(FontWeight.Bolder)
      }      
      .width("100%")
      .height("100%")
      .justifyContent(FlexAlign.Center)
    }    
    .width("100%")
    .height("100%")
    .backgroundColor("#a2be80")
    .backgroundImage("", ImageRepeat.NoRepeat)
    .backgroundImageSize(ImageSize.Cover)
    .backgroundImagePosition(Alignment.Center)
  }
  //当自定义组件 显示的时候触发
  aboutToAppear(){
    //延迟5秒钟 做个操作
    setTimeout(function(){
      //操作的内容->跳转
      router.pushUrl({
        url:"pages/Enter"
      })
    },5000)
  }
  pageTransition(){
    PageTransitionEnter({duration:2000,curve:Curve.Friction}).slide(SlideEffect.Left)
    PageTransitionExit({duration:2000,curve:Curve.Smooth}).slide(SlideEffect.Bottom)
  }
}