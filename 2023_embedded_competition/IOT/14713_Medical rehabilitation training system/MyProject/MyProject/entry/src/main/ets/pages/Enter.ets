import router from '@ohos.router';
import prompt from '@ohos.prompt';
import CommonConstants from '../common/constants/CommonConstants';

@Extend(TextInput) function inputStyle () {
  .placeholderColor($r('app.color.placeholder_color'))
  .height($r('app.float.login_input_height'))
  .fontSize($r('app.float.big_text_size'))
  .backgroundColor($r('app.color.background'))
  .width(CommonConstants.FULL_PARENT)
  .padding({ left: CommonConstants.INPUT_PADDING_LEFT })
   .margin({ left: "5vp"})
}
//
// @Extend(Line) function lineStyle () {
//   .width(CommonConstants.FULL_PARENT)
//   .height($r('app.float.line_height'))
//   .backgroundColor($r('app.color.line_color'))
// }


@Entry
@Component
struct Enter {
  @State account: string = '';
  @State password: string = '';
  @State isShowProgress: boolean = false;
  private timeOutId = null;
   // @State message: string = 'The input cannot be empty'


  @Builder imageButton(src: Resource) {
    Button({ type: ButtonType.Circle, stateEffect: true }) {
      Image(src)
    }
    .height($r('app.float.other_login_image_size'))
    .width($r('app.float.other_login_image_size'))
    .backgroundColor($r('app.color.background'))
  }

  login() {
    if (this.account === '' || this.password === '') {
      prompt.showToast({
        message:"The input cannot be empty"
      })
    } else {

      /*
      this.isShowProgress = true;
      if (this.timeOutId === null) {
        this.timeOutId = setTimeout(() => {
          this.isShowProgress = false;
          this.timeOutId = null;
          router.replaceUrl({ url: 'pages/MainPage' });
        }, CommonConstants.LOGIN_DELAY_TIME);
      }
      */
      router.replaceUrl({ url: 'pages/Home' });
    }
  }


  aboutToDisappear() {
    clearTimeout(this.timeOutId);
    this.timeOutId = null;
  }



  build() {
    Column({ space: "0" }) {
      Column() {


        Image($r('app.media.fengmian'))
          .width("314.55px")
          .height("294.52px")
          .offset({ x: "0px", y: "-236.37px" })
          .borderRadius("50vp")
          .margin({ top: "100vp", bottom: "0", left: "0", right: "0" })
          .padding({ top: "0", bottom: "0", left: "0", right: "0" })
        Text("登录账户")
          .width("179.14vp")
          .height("39.98vp")
          .offset({ x: "0px", y: "-207.76px" })
          .fontColor("#337559")
          .textAlign(TextAlign.Center)
          .fontSize("20fp")
          .fontWeight(FontWeight.Bold)
        Column() {

          //用户名
          Row() {
            TextInput({ placeholder: $r('app.string.account')})
              .maxLength(CommonConstants.INPUT_ACCOUNT_LENGTH)
              .type(InputType.Number)
              .inputStyle()
              .onChange((value: string) => {
                this.account = value;
              })
            // Line().lineStyle()
          }
          .width("88%")
          .height("45vp")
          .offset({ x: "0px", y: "35.89px" })
          .borderRadius("30vp")
          .backgroundColor("#F1F3F5")
          .alignItems(VerticalAlign.Center)

          //密码
          Row() {
            TextInput({ placeholder: $r('app.string.password') })
              .maxLength(CommonConstants.INPUT_PASSWORD_LENGTH)
              .type(InputType.Password)
              .inputStyle()
              .onChange((value: string) => {
                this.password = value;
              })
            // Line().lineStyle()
          }
          .width("88%")
          .height("45vp")
          .offset({ x: "0px", y: "70.45px" })
          .borderRadius("30vp")
          .backgroundColor("#F1F3F5")
          .alignItems(VerticalAlign.Center)


          Row() {
            Text("短信验证码登录")
              .width("147.41vp")
              .height("31.11vp")
              .offset({ x: "31.34px", y: "0px" })
              .fontColor("#5a7a5c")
              .textAlign(TextAlign.Center)
              .fontSize("12fp")
              .fontWeight(600)
            Text("忘记密码")
              .width("147.41vp")
              .height("31.11vp")
              .offset({ x: "168.67px", y: "0px" })
              .fontColor("#5a7a5c")
              .textAlign(TextAlign.Center)
              .fontSize("12fp")
              .fontWeight(600)
              .onClick(()=>{
                router.replaceUrl({ url: 'pages/Forgetpwd' });
              })
          }          
          .width("95%")
          .height("35vp")
          .offset({ x: "0px", y: "81px" })
          .alignItems(VerticalAlign.Bottom)
        }
        .width("100%")
        .height("19.52%")
        .offset({ x: "0px", y: "-172.62px" })
        .borderWidth({ bottom: "0" })
        .margin({ bottom: "0" })


        Column() {
          Button("登录")
            .width("155.11vp")
            .height("40.89vp")
            .offset({ x: "0", y: "26.67px" })
            .backgroundColor("#8cae61")
            .fontColor("#337559")
            .fontSize("18fp")
            .fontWeight(FontWeight.Bolder)
            .onClick(() => {
              this.login();
            })

          Button("注册账号")
            .width("155.11vp")
            .height("40.89vp")
            .offset({ x: "0px", y: "52.01px" })
            .backgroundColor("#a2be80")
            .fontColor("#337559")
            .fontSize("18fp")
            .fontWeight(FontWeight.Bolder)
            .onClick(()=>{
              router.replaceUrl({ url: 'pages/LoginPage' });
            })
        }        
        .width("100%")
        .height("15%")
        .offset({ x: "0px", y: "-89.64px" })
        .alignItems(HorizontalAlign.Center)
        //可见或不可见
        if (this.isShowProgress) {
          LoadingProgress()
            .color($r('app.color.loading_color'))
            .width($r('app.float.login_progress_size'))
            .height($r('app.float.login_progress_size'))
            .margin({ top: $r('app.float.login_progress_margin_top') })
        }


        Text("其他方式登录")
          .width("200vp")
          .height("60vp")
          .offset({ x: "0px", y: "52.71px" })
          .fontColor("#5a7a5c")
          .textAlign(TextAlign.Center)
          .fontSize("14fp")
          .fontWeight(600)

        Row({ space: CommonConstants.LOGIN_METHODS_SPACE }) {
          Image($r('app.media.qq'))
            .width(50)
            .height(50)
          Image($r('app.media.weixin'))
            .width(50)
            .height(50)
          Image($r('app.media.wb'))
            .width(50)
            .height(50)
        }
        // Flex() {
        //   Image($r('app.media.qq'))
        //     .width("18%")
        //     .height("80%")
        //     .offset({ x: "37.4vp", y: "0vp" })
        //     .objectFit(ImageFit.Fill)
        //   Image($r('app.media.weixin'))
        //     .width("18%")
        //     .height("80%")
        //     .offset({ x: "82.53vp", y: "0vp" })
        //     .objectFit(ImageFit.Fill)
        //   Image($r('app.media.wb'))
        //     .width("18%")
        //     .height("80%")
        //     .offset({ x: "129.95vp", y: "0vp" })
        //     .objectFit(ImageFit.Fill)
        // }
        // .width("100%")
        // .height("10%")
        // .offset({ x: "0vp", y: "17.93vp" })


      }      
      .width("100%")
      .height("100%")
      .backgroundColor("#a2be80")
      .alignItems(HorizontalAlign.Center)
      .justifyContent(FlexAlign.Center)
    }
    .width("100%")
    .height("100%")
  }
  //当自定义组件 显示的时候触发
  // aboutToAppear(){
  //   //延迟5秒钟 做个操作
  //   setTimeout(function(){
  //     //操作的内容->跳转
  //     router.pushUrl({
  //       url:"pages/Home"
  //     })
  //   },5000)
  // }
  // pageTransition(){
  //   PageTransitionEnter({duration:2000,curve:Curve.Friction}).slide(SlideEffect.Left)
  //   PageTransitionExit({duration:2000,curve:Curve.Smooth}).slide(SlideEffect.Bottom)
  // }
}