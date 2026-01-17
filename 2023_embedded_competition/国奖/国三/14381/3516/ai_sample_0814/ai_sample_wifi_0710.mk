#  Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
#  Licensed under the Apache License, Version 2.0 (the "License");
#  you may not use this file except in compliance with the License.
#  You may obtain a copy of the License at
#
#  http://www.apache.org/licenses/LICENSE-2.0
#
#  Unless required by applicable law or agreed to in writing, software
#  distributed under the License is distributed on an "AS IS" BASIS,
#  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
#  See the License for the specific language governing permissions and
#  limitations under the License.

# Hisilicon ai sample makefile

############################## 编译所需的公共文件
include ./mk.param

############################## 编译后生成的可执行文件名
TARGET := ohos_camera_ai_demo

############################## 编译此工程需要依赖的.c文件如下
OPENCV_LIB_DIR = $(AI_SAMPLE_DIR)/third_party/output/opencv/lib# AI_SAMPLE_DIR 定义在 mk.param 里面
TENNIS_DETECT_DIR = $(AI_SAMPLE_DIR)/scenario/tennis_detect

SMP_SRCS += $(AUDIO_SAMPLE_DIR)/adp/audio_aac_adp.c# AUDIO_SAMPLE_DIR 也定义在 mk.param 里面
SMP_SRCS += $(AUDIO_SAMPLE_DIR)/adp/audio_dl_adp.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_audio.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_isp.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_sys.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vi.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vo.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vpss.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_nnie.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_svp.c
SMP_SRCS += $(NNIE_SAMPLE_DIR)/sample_nnie_software/sample_svp_nnie_software.c
SMP_SRCS += $(AI_SAMPLE_DIR)/ai_infer_process/ai_infer_process.c
SMP_SRCS += $(AI_SAMPLE_DIR)/dependency/audio_test.c
SMP_SRCS += $(AI_SAMPLE_DIR)/ext_util/base_interface.c
SMP_SRCS += $(AI_SAMPLE_DIR)/ext_util/misc_util.c
SMP_SRCS += $(AI_SAMPLE_DIR)/ext_util/posix_help.c
SMP_SRCS += $(AI_SAMPLE_DIR)/interconnection_server/hisignalling.c
SMP_SRCS += $(AI_SAMPLE_DIR)/mpp_help/src/ive_img.c
SMP_SRCS += $(AI_SAMPLE_DIR)/mpp_help/src/osd_img.c
SMP_SRCS += $(AI_SAMPLE_DIR)/mpp_help/src/vgs_img.c
SMP_SRCS += $(AI_SAMPLE_DIR)/scenario/cnn_trash_classify/cnn_trash_classify.c
SMP_SRCS += $(AI_SAMPLE_DIR)/scenario/hand_classify/hand_classify.c
SMP_SRCS += $(AI_SAMPLE_DIR)/scenario/hand_classify/yolov2_hand_detect.c
SMP_SRCS += $(AI_SAMPLE_DIR)/third_party/src/iniparser/src/dictionary.c
SMP_SRCS += $(AI_SAMPLE_DIR)/third_party/src/iniparser/src/iniparser.c
SMP_SRCS += $(AI_SAMPLE_DIR)/smp/sample_media_ai.c

### 以下保存到磁盘相关 
目前只用了 SAMPLE_COMM_IVE_WriteFile()，按理说只要 sample_comm_ive.c ，但是可能还有内层函数用到别的，
# 所以还要其他的 .c 
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_isp.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_sys.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_venc.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vi.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vo.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vpss.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_ive.c
### 以上保存到磁盘相关

### 3516 和 3861 wifi 通信如下
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/address.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/net.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_event.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/encode.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/option.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/uri.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_session.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/pdu.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_debug.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/block.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_hashkey.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_openssl.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_time.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_gnutls.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_notls.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_tinydtls.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/resource.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/coap_io.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/str.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/mem.c
SMP_SRCS += $(THIRD_PARTY_DIR)/libcoap/src/subscribe.c
### 3516 和 3861 wifi 通信如上

############################## 编译此工程需要依赖的.c文件如上


############################## 编译此工程需要依赖的.cpp文件如下
CPP_SRCS += $(AI_SAMPLE_DIR)/smp/sample_media_opencv.cpp
CPP_SRCS += $(TENNIS_DETECT_DIR)/tennis_detect.cpp
CPP_SRCS += $(AI_SAMPLE_DIR)/smp/sample_ai_main.cpp
############################## 编译此工程需要依赖的.cpp文件如上

############################## 编译此工程需要包含的头文件如下
CFLAGS += -I$(NNIE_SAMPLE_DIR)/sample_nnie_software
CFLAGS += -I$(NNIE_SAMPLE_DIR)/smp
CFLAGS += -I$(AUDIO_SAMPLE_DIR)/adp
CFLAGS += -I$(AI_SAMPLE_DIR)/ai_infer_process
CFLAGS += -I$(AI_SAMPLE_DIR)/smp
CFLAGS += -I$(AI_SAMPLE_DIR)/ext_util
CFLAGS += -I$(AI_SAMPLE_DIR)/dependency
CFLAGS += -I$(AI_SAMPLE_DIR)/interconnection_server
CFLAGS += -I$(AI_SAMPLE_DIR)/scenario/cnn_trash_classify
CFLAGS += -I$(AI_SAMPLE_DIR)/scenario/hand_classify
CFLAGS += -I$(TENNIS_DETECT_DIR)
CFLAGS += -I$(AI_SAMPLE_DIR)/mpp_help/include
CFLAGS += -I$(AI_SAMPLE_DIR)/third_party/src/iniparser/src
CFLAGS += -Wno-psabi -I$(AI_SAMPLE_DIR)/third_party/output/opencv/include/opencv4

### 以下保存到磁盘相关
# 好像不用包括 sample_comm_ive.h ，不知道为什么。在 resize_crop.mk 中也不用，不懂
### 以上保存到磁盘相关

CFLAGS += -I$(JPEG_DIR)/include

### 3516 和 3861 wifi 通信如下
CFLAGS += -I$(AI_SAMPLE_DIR)/histreaming_server/include
CFLAGS += -I$(THIRD_PARTY_DIR)/cJSON
CFLAGS += -I$(THIRD_PARTY_DIR)/libcoap
CFLAGS += -I$(THIRD_PARTY_DIR)/libcoap/include
CFLAGS += -I$(THIRD_PARTY_DIR)/libcoap/include/coap2
### 3516 和 3861 wifi 通信如上
############################## 编译此工程需要包含的头文件如上

############################## 编译此工程需要依赖的库函数如下
MPI_LIBS += -L$(OPENCV_LIB_DIR)
MPI_LIBS += -lopencv_world -lpthread -lrt -ldl

### 增加了 -ljpeg
# MPI_LIBS += -L$(JPEG_DIR)/lib/ # 不用自己指定库文件，因为系统自带了。
# MPI_LIBS += -L$(JPEG_DIR)/lib/libjpeg.a # 不用静态库，因为暂时不会用，如果用了，链接其他动态库就编译错误。
MPI_LIBS += -ljpeg # 必须要在这里增加 -ljpeg 链接动态库，不然编译报错。因为虽然 <jpeglib.h> 是自带的，但是编译时需要包括相应的 .c ，
# 这里没有 .c ，只有已经打包好的库文件，所以需要在编译时链接到 jpeg.so 。
### 增加了 -ljpeg

### VPSS旋转相关
# 库文件： libmpi.a ，不用 libmpi.so （按照文档）但是好像实际用的是 .so 。
# libmpi.a 在 Z:\home\openharmony\device\soc\hisilicon\hi3516dv300\sdk_liteos\mpp\lib
# libmpi.so 在 Z:\usr\lib\x86_64-linux-gnu

# MPI_LIBS += -lmpi # 如果编译动态库 libmpi.so ，用这个。实际不需要自己指定动态库位置，应该是默认已经指定好了。

# 如下是两个链接静态库的参考，好像不需要指定 -l ，只要包括静态库就好了
# MPI_LIBS += $(HISM_SERVER_SAMPLE_DIR)/lib/libcoap_static.a 
# MPI_LIBS += $(MPI_DIR)/libmpi.a
# 如上是两个链接静态库的参考
### VPSS旋转相关

### 3516 和 3861 wifi 通信如下
MPI_LIBS += $(AI_SAMPLE_DIR)/histreaming_server/lib/libhistreaminglink.a
MPI_LIBS += $(AI_SAMPLE_DIR)/histreaming_server/lib/libcoap_static.a
### 3516 和 3861 wifi 通信如上
############################## 编译此工程需要依赖的库函数如上

############################## 根据实际的类型设置，可以用set_sensor脚本设置
SENSOR0_TYPE = -DSENSOR0_TYPE=SONY_IMX335_MIPI_4M_30FPS_12BIT
SENSOR1_TYPE = -DSENSOR1_TYPE=SONY_IMX335_MIPI_4M_30FPS_12BIT
CFLAGS += $(SENSOR0_TYPE)
CFLAGS += $(SENSOR1_TYPE)

### 3516 和 3861 wifi 通信如下
_PLATFORM_LINUX = -D_PLATFORM_LINUX
WITH_POSIX = -DWITH_POSIX
CFLAGS += $(_PLATFORM_LINUX)
CFLAGS += $(WITH_POSIX)
### 3516 和 3861 wifi 通信如上

# 编译工程所需的mk文件
include ./sdk_linux.mk


