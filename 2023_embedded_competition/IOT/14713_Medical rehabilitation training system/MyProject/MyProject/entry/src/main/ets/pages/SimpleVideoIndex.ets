import { VideoModule } from '../view/IndexModule';
import { SwiperVideo } from '../view/IndexSwiper';
import { LIST, MARGIN_FONT_SIZE, ALL_PERCENT } from '../common/constants/CommonConstants';
import VideoTitleBar from '../view/VideoTitleBar';

//The start index of the application
@Entry
@Component
struct SimpleVideoIndex {
  build() {
    Column({ space: MARGIN_FONT_SIZE.FOURTH_MARGIN }) {
     VideoTitleBar({title:$r('app.string.video_title')})
      //视频轮播组件
      SwiperVideo()
      List() {
        ForEach(LIST, (item) => {
          ListItem() {
            VideoModule({ moduleName: item }).margin({ top: MARGIN_FONT_SIZE.FIRST_MARGIN })
          }
        }, item => JSON.stringify(item))
      }
      .listDirection(Axis.Vertical)
      .margin({ top: MARGIN_FONT_SIZE.THIRD_MARGIN })
    }
    .width(ALL_PERCENT)
    .height(ALL_PERCENT)
    .backgroundColor(("#a2be80"))
  }
}

function 课程(课程: any): Resource {
throw new Error('Function not implemented.');
}
