import router from '@ohos.router'
import prompt from '@ohos.prompt';
import CommonConstants from '../common/constants/CommonConstants'
@Extend(TextInput) function inputStyle () {
  .placeholderColor($r('app.color.placeholder_color'))
  .height($r('app.float.login_input_height'))
  .fontSize($r('app.float.big_text_size'))
  .backgroundColor($r('app.color.background'))
  .width(CommonConstants.FULL_PARENT)
  .padding({ left: CommonConstants.INPUT_PADDING_LEFT })
  .margin({ left: "10vp"})
}

@Entry
@Component
struct LoginPage {
  @State account: string = '';
  @State password: string = '';
  @State password1: string = '';
  @State isShowProgress: boolean = false;
  private timeOutId = null;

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
      router.replaceUrl({ url: 'pages/Enter' });
    }
  }

  aboutToDisappear() {
    clearTimeout(this.timeOutId);
    this.timeOutId = null;
  }

  build() {
    Column() {
      Text("注册")
        .width("200vp")
        .height("60vp")
        .offset({ x: "0px", y: "126.25px" })
        .fontColor("#337559")
        .textAlign(TextAlign.Center)
        .fontSize("35fp")
        .fontWeight(FontWeight.Bolder)
      Image($r('app.media.Account'))
        .width("40%")
        .height("18%")
        .offset({ x: "0px", y: "200.07px" })
        .objectFit(ImageFit.Fill)
      Column() {
        Row() {
          // Row() {
            TextInput({ placeholder: "账号" })
              .maxLength(CommonConstants.INPUT_ACCOUNT_LENGTH)
              .type(InputType.Number)
              .inputStyle()
              .onChange((value: string) => {
                this.account = value;
              })
          // }
          // .width("88%")
          // .height("24.13%")
          // .offset({ x: "108px", y: "33.73px" })
          // .borderRadius("30vp")
          // .backgroundColor("#ffffff")
          // .alignItems(VerticalAlign.Center)
        }
        .width("88%")
        .height("24.13%")
        .alignItems(VerticalAlign.Center)

        Row() {
          TextInput({ placeholder: "密码" })
            .maxLength(CommonConstants.INPUT_ACCOUNT_LENGTH)
            .type(InputType.Password)
            .inputStyle()
            .onChange((value: string) => {
              this.password = value;
            })
        }
        .width("88%")
        .height("24.13%")
        .alignItems(VerticalAlign.Center)

        Row() {
          TextInput({ placeholder: "确认密码" })
            .maxLength(CommonConstants.INPUT_ACCOUNT_LENGTH)
            .type(InputType.Password)
            .inputStyle()
            .onChange((value: string) => {
              this.password = value;
            })
        }
        .width("88%")
        .height("24.13%")
        .alignItems(VerticalAlign.Center)
      }
      .width("100%")
      .height("40%")
      .offset({ x: "0px", y: "287.87px" })

      if (this.isShowProgress) {
        LoadingProgress()
          .color($r('app.color.loading_color'))
          .width($r('app.float.login_progress_size'))
          .height($r('app.float.login_progress_size'))
          .margin({ top: $r('app.float.login_progress_margin_top') })
      }

      Button("确认")
        .width("155.11vp")
        .height("40.89vp")
        .offset({ x: "0px", y: "51.87px" })
        .backgroundColor("#8cae61")
        .fontColor("#337559")
        .fontSize("18fp")
        .fontWeight(FontWeight.Bolder)
        .onClick(()=>{
          this.login();
        })
    }
    .width("100%")
    .height("100%")
    .backgroundColor("#a2be80")
    .alignItems(HorizontalAlign.Center)
  }
}