#ifndef R60ABD1_H
#define R60ABD1_H
#define UART_BUFFER_SIZE        256
#define UART_ID 1
void Usart1_init(void);
typedef enum{
    _open,
    _off
}switch_;

//环形缓冲区
typedef struct {
    uint8_t buffer[UART_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
} ring_buffer_t;
//通信协议枚举
typedef enum {
    FIND_HEADER_1,//固定头
    FIND_HEADER_2,//固定头
    READ_CONTROL,//控制字
    READ_COMMAND,//命令字
    READ_LENGTH_HIGH,//长度
    READ_LENGTH_LOW,
    READ_DATA,//数据
    READ_CHECKSUM,//校验和  
    READ_TAIL_1,//帧尾
    READ_TAIL_2,//帧尾
} parse_state_t;

//解析数据结构体
typedef struct {
    parse_state_t state;
    uint8_t frame_buffer[128];
    uint16_t frame_index;
    uint16_t data_length;
} frame_parser_t;


/**
 * Hr_control 心率控制字
 * Br_control 呼吸控制字
 * Sleep_control 睡眠数据控制字
 */
typedef enum{
    Hr_control=0x85,
    Br_control=0x81, 
    Sleep_control=0x84,
    Body_control=0x80,
}Control_type;


/** 
 * 雷达模式枚举
 * real_time 实时模式
 * sleep_mode 睡眠模式
 */
typedef enum{
    real_time,
    sleep_mode
}Radar_mode;


/** 
 * 睡眠状态枚举
 * Sleep_completed 睡眠完成
 * Sleep_No_completed 睡眠未完成
 */
typedef enum{
    Sleep_completed,
    Sleep_No_completed
}sleep_sta;


/** 
 * 睡眠质量枚举
 * none_ 无
 * well 良好
 * ordinary 一般
 * nogood 较差
 */
typedef enum{
    none_,
    well,
    ordinary,
    nogood
}sleep_quality;

//睡眠模式10min上报结构体
typedef struct {
    sleep_sta _over;//睡眠状态
    uint8_t _Bed;//是否入床标志位 0:否 1:是
    uint16_t All_time;//睡眠总时间
} Real_time_Sleep_data;

//睡眠完成上报结构体
typedef struct {
    uint8_t score;//睡眠得分0-100
    uint8_t sober_time;//清醒时间占比
    uint8_t Light_sleep_time;//浅睡时间占比
    uint8_t deep_sleep_time;//深睡时间占比
    uint8_t turn_over;//翻身次数
    uint8_t average_hr;//平均心率
    uint8_t average_br;//平均呼吸
    sleep_quality quality;//睡眠质量.0x00 无, 0x01 睡眠质量良好, 0x02 睡眠质量一般, 0x03 睡眠质量较差
} Sleep_complete_data;

// 雷达帧解析后的数据结构
typedef struct {
    uint8_t valid;//帧是否有效
    uint8_t Body_data;
    uint8_t heart_data;
    uint8_t breathing_data;
    Real_time_Sleep_data Real_time_data;
    Sleep_complete_data complete_data;
} radar_data_t;



int ring_buffer_write(ring_buffer_t *rb, const uint8_t *data, size_t len) ;
int ring_buffer_read(ring_buffer_t *rb, uint8_t *out) ;
void ring_buffer_reset(ring_buffer_t *rb);

int parse_frame_from_ring_buffer(ring_buffer_t *rb, uint8_t *frame, uint16_t *frame_len, frame_parser_t *parser);
int ParseRadarFrame(const uint8_t *buffer, uint16_t length, radar_data_t *output);
void vHr_Function(switch_ valun);
void vBreathe_Function(switch_ valun);
void vBody_Function(switch_ valun);
void R60ABD_RST(void);
void vMode_Function(Radar_mode valun);
#endif
