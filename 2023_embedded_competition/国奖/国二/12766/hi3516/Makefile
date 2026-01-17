include mk.param

SENSOR0_TYPE = SONY_IMX335_MIPI_4M_30FPS_12BIT
SENSOR1_TYPE = SONY_IMX335_MIPI_4M_30FPS_12BIT

TARGET := smart_trash_bin

SMP_SRCS += $(wildcard $(PWD)/*.c)
SMP_SRCS += $(wildcard $(PWD)/mpp_help/*.c)
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_sys.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_isp.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vi.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vpss.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_vo.c
SMP_SRCS += $(PLATRORM_COMMON_DIR)/sample_comm_venc.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_svp.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_ive.c
SMP_SRCS += $(SVP_COMMON_DIR)/sample_comm_nnie.c
SMP_SRCS += $(NNIE_SAMPLE_DIR)/sample_nnie_software/sample_svp_nnie_software.c

CFLAGS += -I. \
		-Impp_help \
		-I$(NNIE_SAMPLE_DIR)/sample_nnie_software
CFLAGS += -DSENSOR0_TYPE=$(SENSOR0_TYPE) -DSENSOR1_TYPE=$(SENSOR1_TYPE)

include $(SCRIPT_ROOT)/sdk_linux.mk
