# 基于FPGA的Genx320摄像头驱动

## 一、前言
本文档用于说明在高云Tang Mega 138k pro FPGA开发板上对Genx320摄像头进行配置和数据接收并转发到上位机解码显示图像的设计方法。

## 二、系统概述
### 1、硬件平台介绍
本项目采用高云Tang Mega 138k pro FPGA开发平台，其具有丰富的逻辑资源和高速接口：
* 具有MIPI-DPHY硬核，单lane支持最大2.5Gbps的通信速率，满足摄像头最高1.5Gbps的通信速率要求。
* 有千兆以太网接口和pcie接口，方便将数据传输至上位机。
* 逻辑资源丰富，为后期可能在FPGA上部署解码模块预留资源。
### 2、软件架构介绍
- 本项目通过在FPGA上部署Cortex-M0软核对摄像头进行配置和控制，软核实现了软件模拟I2C与摄像头进行通信。软核代码software文件夹下。
- FPGA 实现了 MIPI 接口协议的接收模块，将接收到的图像数据缓存并通过千兆网口发送模块按照以太网协议打包发送至上位机。
- 上位机使用Python编写，接收UDP数据包并解码显示图像。
## 三、摄像头配置
Genx320的结构框图如下： ![Genx320结构框图](Genx320结构框图.png)
因此，需要对模拟侧的bias和数字侧的ROI,ESP,EDF,MIPI进行配置。

其中ESP的框图为：
![ESP结构框图](ESP结构框图.png)
由于控制输出数据格式的引脚在该模组上未引出，因此该模组不支持Histogram数据格式，仅支持输出EVT数据格式。

ESP数据通路如上图所示，每个模块可单独进行配置，可以控制其是否对数据进行处理。

### 1、上电步骤
摄像头需要严格按照数据手册中的上电时序进行上电操作，步骤如下：
```c
PWR_1V1(1);delay_ms(1); // DVDD on
PWR_1V8(1);delay_ms(1); // VDDIO on
PWR_2V5(1);delay_ms(1); // AVDD on
CLK(1);
delay_ms(2);
RST(1);
delay_ms(500);
```
### 2、初始化步骤
参考数据手册将摄像头寄存器地址映射以及控制位映射制作为“genx320_registers.h”文件，方便对寄存器进行操作。
1. 软复位
2. 上电并配置MIPI，数据类型，包大小等
3. EDF模块配置，配置输出数据格式为EVT2.0
4. 模拟端bias配置
5. bgen配置
初始化代码如下：
```c
void genx320_init(void)
{
  Write(0x0000001C, 0x00000001);
  delay_us(10000);
  Write(0x0000F004, 0x00000001);
  delay_us(10000);
  Write(0x0000F004, 0x00000000);
  delay_us(10000);
  // MIPI配置
  write_field(mipi_csi_frame_ctrl, pkt_timeout_en, 0);
  write_field(mipi_csi_frame_ctrl, pkt_fix_rate_en, 0);
  write_field(mipi_csi_frame_ctrl, frame_fix_rate_en, 0);
  write_field(mipi_csi_frame_ctrl, pkt_fix_size_en, 0);
  write_field(mipi_csi_frame_ctrl, frame_fix_size_en, 0);
  write_field(mipi_csi_ctrl, data_type, 0x2A);
  write_field(mipi_csi_ctrl, pkt_size, 4096);
  write_field(sram_initn, mipi_initn, 1);
  write_field(sram_pd1, mipi_pd, 0);
  // EDF配置
  write_field(edf_pipeline_control, enable, 1);
  write_field(edf_pipeline_control, bypass, 0);
  write_field(edf_control, format, 0);

  write_field(bgen_ctrl, bias_rstn_hv, 1);
  write_field(bgen_ctrl, bias_rstn_lv, 1);
  // Analog配置
  delay_us(200);
  Write(0x00001104, 0x01010019);
  Write(0x00001128, 0x01010019);
  Write(0x0000110C, 0x01010015);
  Write(0x00001130, 0x01010014);
  Write(0x00001000, 0x0301003D);
  Write(0x00001004, 0x03010022);
  Write(0x00001008, 0x0101003F);
  Write(0x00001100, 0x03010028);
  Write(0x00001104, 0x01010019);
  Write(0x00001108, 0x01010033);
  Write(0x0000110C, 0x0101001C);
  Write(0x00001110, 0x01010039);
  Write(0x00001114, 0x0309000A);
  Write(0x00001118, 0x03010038);
  Write(0x0000111C, 0x03000074);
  Write(0x00001120, 0x010000A4);
  // bgen
  write_field(bgen_ctrl, burst_transfer_hv_bank_0, 1);
  write_field(bgen_ctrl, burst_transfer_lv_bank_0, 1);
  write_field(bgen_ctrl, burst_transfer_hv_bank_1, 0);
  write_field(bgen_ctrl, burst_transfer_lv_bank_1, 0);
}
```

### 3、启动步骤
初始化完成后即可控制摄像头输出数据流，开启输出代码如下：
```c
void genx320_start(void)
{
    // DIGITAL: MIPI enable
    write_field(mipi_csi_ctrl, enable, 1);
    // DIGITAL: RO exit LowPower + timebase enable
    write_field(ro_lp_ctrl, lp_cnt_en, 0);
    write_field(ro_lp_ctrl, lp_output_disable, 0);
    write_field(ro_lp_ctrl, lp_keep_th, 0);
    write_field(ro_time_base_ctrl, time_base_enable, 1);
    // ANALOG 
    delay_us(1);
    Write(0x0000002C, 0x0022C724);// ro_td_ctrl; 
    write_field(roi_ctrl, px_roi_halt_programming, 1);
    write_field(roi_ctrl, px_sw_rstn, 1);
    write_field(roi_ctrl, roi_td_en, 1);
    delay_us(1);
}
```
### 4、其它配置

#### bias配置


#### ROI配置
ROI是指Region Of Interest,即感兴趣的区域，只有当事件处于ROI中事件才会被使用。可以使用如下函数进行ROI的配置；
```c
void genx320_set_roi_window(uint8_t window_index,uint32_t start_x,uint32_t start_y,
                            uint32_t end_x, uint32_t end_y)
{
  uint32_t reg_addr;
  uint32_t reg_val=0;
  if(window_index > MAX_ROI_WINDOWS) return;
  write_field(roi_ctrl, roi_td_en, 1);
  write_field(roi_ctrl, px_iphoto_en, 0);
  write_field(roi_ctrl, px_roi_halt_programming, 0); 
  
  reg_addr = 8*window_index + 0x0400;
  reg_val |= start_x;
  reg_val |= end_x << 16;
  Write(reg_addr, reg_val);
  reg_addr = 8*window_index + 0x0404;
  reg_val |= start_y;
  reg_val |= end_y << 16;
  Write(reg_addr, reg_val);
  
  write_field(roi_master_ctrl, master_en, 1);
  write_field(roi_master_ctrl, win_nb, 18);
  write_field(roi_master_ctrl, master_mode, 0);
  write_field(roi_master_ctrl, master_run, 1);
}
```
函数的第一个参数为选择哪一个ROI窗口，Genx320支持配置18个ROI矩形窗口。其余参数为矩形窗口的坐标。

注意ROI重叠区域会偶数相互抵消。例如ROI窗口1与ROI窗口2重叠的部分会变为不可见，若此时再使用ROI窗口3覆盖此区域，此区域又会变为可见。

#### FLIP X/Y
将图像按X轴或Y轴翻转
```c
write_field(ro_readout_ctrl, ro_flip_x, 1);
write_field(ro_readout_ctrl, ro_flip_y, 1);
```

#### Digital cropping
数字裁剪的作用是将超出数字窗口的事件移除掉，这与ROI的作用相同，但不同点是，ROI不支持在运行的过程中进行裁剪，必须复位后才能生效。而数字裁剪可以在运行的过程中裁剪，而不打断事件的输出。代码如下：
```c
void genx320_set_digital_crop(uint8_t enable, uint16_t start_x, uint16_t start_y,
                              uint16_t end_x, uint16_t end_y)
{
  if(enable){
    write_field(ro_oor_ctrl, oor_crop_enable, 1);// 开启digital crop
    write_field(ro_oor_ctrl, oor_crop_reset_orig, 0);// 不改变事件坐标
    write_field(ro_oor_start_pos, oor_crop_start_x, start_x);
    write_field(ro_oor_start_pos, oor_crop_start_y, start_y);
    write_field(ro_oor_end_pos, oor_crop_end_x, end_x);
    write_field(ro_oor_end_pos, oor_crop_end_y, end_y);
  }
  else{
    write_field(ro_oor_ctrl, oor_crop_enable, 0);
  }
}
```

#### NFL Nosie Filter
Noise FiLter（NFL）测量事件速率，并且仅当速率在特定范围内时才传播像素活动。非CD事件始终保留.

NFL可以过滤掉低于可编程事件率阈值和/或高于可编程事件速率阈值的事件。因此，NFL在低事件率嘈杂的静态场景和/或高事件率闪烁场景中节省了带宽和功耗。



## 四、MIPI数据接收与网口转发
通过FPGA的MIPI-DPHY接口接收摄像头发送的数据，然后将数据封装到UDP数据包中通过千兆网口发送到上位机。具体实现代码见FPGA工程。


## 五、上位机EVT2.0解码成像
### EVT2.0数据格式
EVT2.0的一个事件为32位，32位中包含4段信息。
1. 31-28：4bit表示事件类型。
2. 27-22：6bit表示时间戳。
3. 21-11；11bit表示事件x坐标。
4. 10-0；11bit表示事件y坐标。
  
因此，编写上位机解码的python代码如下：
```python
def evt20_decode(data):
    img_p = np.zeros((320, 320, 1), dtype=np.uint8)
    img_n = np.zeros((320, 320, 1), dtype=np.uint8)
    data = np.frombuffer(data, dtype=np.uint32)

    cd_type = data >> 28
    # timestamp = (data >> 22) & 0x3F
    x = (data >> 11) & 0x7FF
    y = data & 0x7FF

    # 使用布尔索引进行向量化操作
    mask_p = (cd_type == 0)  # 条件为 cd_type == 0 的掩码
    mask_n = (cd_type == 1)  # 条件为 cd_type == 1 的掩码

    # 将满足条件的像素批量加 1
    np.add.at(img_p, (y[mask_p], x[mask_p]), 1)  
    np.add.at(img_n, (y[mask_n], x[mask_n]), 1) 

    img = np.where(img_p > img_n, 0, img_p - img_n)

    return img
```

## 六、效果展示
上位机可以设置生成一张图片所使用事件的数量。

以下是拍摄旋转扇叶的效果视频。
<video width="1080" height="720" controls>
    <source src="fan.mp4" type="video/mp4">
</video>