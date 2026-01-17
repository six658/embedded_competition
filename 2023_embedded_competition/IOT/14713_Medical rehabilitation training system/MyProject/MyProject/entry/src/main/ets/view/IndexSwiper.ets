import { SWIPER_VIDEOS } from '../viewmodel/VideoData';
import { STRING_PERCENT, MARGIN_FONT_SIZE, SECOND_PAGE } from '../common/constants/CommonConstants';

@Component
export struct SwiperVideo {

  build() {
    Column() {
      Swiper() {
        ForEach(SWIPER_VIDEOS, item => {
          SwiperItem({ imageSrc: item.image, source: $rawfile('VIDEO.mp4') })
        }, item => JSON.stringify(item))
      }
      .autoPlay(true)
    }
    //样式设置
    .height(STRING_PERCENT.INDEX_SWIPER_HEIGHT_PERCENT)
    .width(STRING_PERCENT.INDEX_COMPONENT_WITH_PERCENT)
    .backgroundColor("#a2be80")
    .margin({ 
	    left: STRING_PERCENT.INDEX_SWIPER_LEFT_RIGHT_MARGIN,
      right: STRING_PERCENT.INDEX_SWIPER_LEFT_RIGHT_MARGIN,
      top: MARGIN_FONT_SIZE.FOURTH_MARGIN
	})
  }
}

@Component
struct SwiperItem {
  private imageSrc: Resource;
  private source: Resource;

  build() {
    // 跳转一：使用Navigator组件跳转到视频播放界面
    Navigator({ target: SECOND_PAGE, type: NavigationType.Push }) {
      Image(this.imageSrc)
        .borderRadius(MARGIN_FONT_SIZE.FIRST_MARGIN)
    }
    .params({ source: this.source })
  }
}

