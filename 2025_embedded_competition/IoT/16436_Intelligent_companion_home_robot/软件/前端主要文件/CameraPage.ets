import { webview } from '@kit.ArkWeb';

@Entry
@Component
struct CameraPage {
  controller: webview.WebviewController = new webview.WebviewController();

  build() {
    Column() {
      // 加载后端摄像头网页
      Web({ src: 'http://192.168.180.154:4000', controller: this.controller })
    }
  }
}

export default CameraPage;