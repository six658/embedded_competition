# 编译所需的公共文件
include ./mk.param

# 编译后生成的可执行文件名
TARGET := enhance

Enhance_DIR := $(TAURUS_ROOT)/enhance

# 编译此工程需要依赖的.c或.cpp文件
SMP_SRCS += $(Enhance_DIR)/main.c
SMP_SRCS += $(Enhance_DIR)/media.c
SMP_SRCS += $(Enhance_DIR)/nnie.c
SMP_SRCS += $(Enhance_DIR)/task.c
SMP_SRCS += $(Enhance_DIR)/vgs_img.c
SMP_SRCS += $(Enhance_DIR)/ive_img.c
SMP_SRCS += $(Enhance_DIR)/utils.c
SMP_SRCS += $(Enhance_DIR)/model.c
SMP_SRCS += $(Enhance_DIR)/sample_comm_venc.c
SMP_SRCS += $(Enhance_DIR)/rtsp_ai.c
SMP_SRCS += $(Enhance_DIR)/rtspservice.c
SMP_SRCS += $(Enhance_DIR)/rtsputils.c
SMP_SRCS += $(Enhance_DIR)/ringfifo.c
SMP_SRCS += $(Enhance_DIR)/rtputils.c
SMP_SRCS += $(Enhance_DIR)/venc_ai.c
SMP_SRCS += $(Enhance_DIR)/switch.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_isp.c	# 被sample_comm_vi.c里的一些东西引用了。。。
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_sys.c
#SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_venc.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vi.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vo.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vpss.c
#SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_ive.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_svp.c

# 编译此工程需要包含的头文件夹
CFLAGS += -I$(Enhance_DIR)

# 编译此工程需要依赖的库函数
MPI_LIBS += -lpthread

# 根据实际的类型设置，可以用set_sensor脚本设置
SENSOR0_TYPE = -DSENSOR0_TYPE=SONY_IMX335_MIPI_4M_30FPS_12BIT
SENSOR1_TYPE = -DSENSOR1_TYPE=SONY_IMX335_MIPI_4M_30FPS_12BIT
CFLAGS += $(SENSOR0_TYPE)
CFLAGS += $(SENSOR1_TYPE)

# 编译工程所需的mk文件
include ./sdk_linux.mk
