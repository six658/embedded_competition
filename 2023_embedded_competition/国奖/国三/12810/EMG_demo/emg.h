#ifndef EMG_H
#define EMG_H

// coefficients of transfer function of LPF
// coef[sampleFreqInd][order]
static float lpf_numerator_coef[2][3] = {{0.3913, 0.7827, 0.3913},
                                         {0.1311, 0.2622, 0.1311}};
static float lpf_denominator_coef[2][3] = {{1.0000, 0.3695, 0.1958},
                                           {1.0000, -0.7478, 0.2722}};
// coefficients of transfer function of HPF
static float hpf_numerator_coef[2][3] = {{0.8371, -1.6742, 0.8371},
                                         {0.9150, -1.8299, 0.9150}};
static float hpf_denominator_coef[2][3] = {{1.0000, -1.6475, 0.7009},
                                           {1.0000, -1.8227, 0.8372}};                                          
// coefficients of transfer function of anti-hum filter
// coef[sampleFreqInd][order] for 50Hz
static float ahf_numerator_coef_50Hz[2][6] = {
    {0.9522, -1.5407, 0.9522, 0.8158, -0.8045, 0.0855},
    {0.5869, -1.1146, 0.5869, 1.0499, -2.0000, 1.0499}};
static float ahf_denominator_coef_50Hz[2][6] = {
    {1.0000, -1.5395, 0.9056, 1.0000 - 1.1187, 0.3129},
    {1.0000, -1.8844, 0.9893, 1.0000, -1.8991, 0.9892}};
static float ahf_output_gain_coef_50Hz[2] = {1.3422, 1.4399};
// coef[sampleFreqInd][order] for 60Hz
static float ahf_numerator_coef_60Hz[2][6] = {
    {0.9528, -1.3891, 0.9528, 0.8272, -0.7225, 0.0264},
    {0.5824, -1.0810, 0.5824, 1.0736, -2.0000, 1.0736}};
static float ahf_denominator_coef_60Hz[2][6] = {
    {1.0000, -1.3880, 0.9066, 1.0000, -0.9739, 0.2371},
    {1.0000, -1.8407, 0.9894, 1.0000, -1.8584, 0.9891}};
static float ahf_output_gain_coef_60Hz[2] = {1.3430, 1.4206};

//滤波器类型
typedef enum {
    FILTER_TYPE_LOWPASS,
    FILTER_TYPE_HIGHPASS
} FILTER_TYPE;

//采样频率
typedef enum {
    SAMPLE_FREQ_500HZ,
    SAMPLE_FREQ_1000HZ
} SAMPLE_FREQUENCY;
//陷波频率
typedef enum {
    NOTCH_FREQ_50HZ,
    NOTCH_FREQ_60HZ
} NOTCH_FREQUENCY;

//高通、低通
typedef struct {
    float states[2];
    float num[3];
    float den[3];
} FILTER_2nd;
//陷波
typedef struct {
    float num[6];
    float den[6];
    float states[5];
    float gain;
} FILTER_4th;

//对象
FILTER_2nd LPF;
FILTER_2nd HPF;
FILTER_4th AHF;

//低通初始化
void LPFinit(SAMPLE_FREQUENCY sampleFreq){
    LPF.states[0] = 0;
    LPF.states[1] = 0;
    if (sampleFreq == SAMPLE_FREQ_500HZ) {
        for (int i = 0; i < 3; i++) {
            LPF.num[i] = lpf_numerator_coef[0][i];
            LPF.den[i] = lpf_denominator_coef[0][i];
            }
    } else if (sampleFreq == SAMPLE_FREQ_1000HZ) {
        for (int i = 0; i < 3; i++) {
            LPF.num[i] = lpf_numerator_coef[1][i];
            LPF.den[i] = lpf_denominator_coef[1][i];
        }
    }
}

//高通初始化
void HPFinit(SAMPLE_FREQUENCY sampleFreq){
    HPF.states[0] = 0;
    HPF.states[1] = 0;
    if (sampleFreq == SAMPLE_FREQ_500HZ) {
        for (int i = 0; i < 3; i++) {
            HPF.num[i] = hpf_numerator_coef[0][i];
            HPF.den[i] = hpf_denominator_coef[0][i];
            }
    } else if (sampleFreq == SAMPLE_FREQ_1000HZ) {
        for (int i = 0; i < 3; i++) {
            HPF.num[i] = hpf_numerator_coef[1][i];
            HPF.den[i] = hpf_denominator_coef[1][i];
        }
    }
}

//陷波初始化
void AHFinit(SAMPLE_FREQUENCY sampleFreq,NOTCH_FREQUENCY northfreq){
    AHF.gain = 0;
    for (int i = 0; i < 4; i++) {
        AHF.states[i]=0;   
    } 
    if (northfreq == NOTCH_FREQ_50HZ) {
        if (sampleFreq == SAMPLE_FREQ_500HZ) {
            for (int i = 0; i < 6; i++) {
                AHF.num[i] = ahf_numerator_coef_50Hz[0][i];
                AHF.den[i] = ahf_denominator_coef_50Hz[0][i];
            }
            AHF.gain = ahf_output_gain_coef_50Hz[0];
        } else if (sampleFreq == SAMPLE_FREQ_1000HZ) {
            for (int i = 0; i < 6; i++) {
                AHF.num[i] = ahf_numerator_coef_50Hz[1][i];
                AHF.den[i]= ahf_denominator_coef_50Hz[1][i];
            }
            AHF.gain = ahf_output_gain_coef_50Hz[1];
        }
    }else if(northfreq == NOTCH_FREQ_60HZ){
        if (sampleFreq == SAMPLE_FREQ_500HZ) {
            for (int i = 0; i < 6; i++) {
                AHF.num[i] = ahf_numerator_coef_60Hz[0][i];
                AHF.den[i] = ahf_denominator_coef_60Hz[0][i];
            }
            AHF.gain = ahf_output_gain_coef_60Hz[0];
        } else if (sampleFreq == SAMPLE_FREQ_1000HZ) {
            for (int i = 0; i < 6; i++) {
                AHF.num[i] = ahf_numerator_coef_60Hz[1][i];
                AHF.den[i] = ahf_denominator_coef_60Hz[1][i];
            }
            AHF.gain = ahf_output_gain_coef_60Hz[1];
        }
    }

}

//低通滤波
float LPFupdate(float input){
    float tmp = (input - LPF.den[1] * LPF.states[0] - LPF.den[2] * LPF.states[1]) / LPF.den[0];
    float output = LPF.num[0] * tmp + LPF.num[1] * LPF.states[0] + LPF.num[2] * LPF.states[1];
    // save last states
    LPF.states[1] = LPF.states[0];
    LPF.states[0] = tmp;
    return output;
}
//高通滤波
float HPFupdate(float input){
    float tmp = (input - HPF.den[1] * HPF.states[0] - HPF.den[2] * HPF.states[1]) / HPF.den[0];
    float output = HPF.num[0] * tmp + HPF.num[1] * HPF.states[0] + HPF.num[2] * HPF.states[1];
    // save last states
    HPF.states[1] = HPF.states[0];
    HPF.states[0] = tmp;
    return output;
}
//陷波滤波
float AHFupdate(float input){
        float output;
        float stageIn;
        float stageOut;

        stageOut  = AHF.num[0] * input + AHF.states[0];
        AHF.states[0] = (AHF.num[1] * input + AHF.states[1]) - AHF.den[1] * stageOut;
        AHF.states[1] = AHF.num[2] * input - AHF.den[2] * stageOut;
        stageIn   = stageOut;
        stageOut  = AHF.num[3] * stageOut + AHF.states[2];
        AHF.states[2] = (AHF.num[4] * stageIn + AHF.states[3]) - AHF.den[4] * stageOut;
        AHF.states[3] = AHF.num[5] * stageIn - AHF.den[5] * stageOut;

        output = AHF.gain * stageOut;

        return output;
}

//初始化
void EMGflitersinit(SAMPLE_FREQUENCY sampleFreq,
                    NOTCH_FREQUENCY  northfreq
                         ){
    LPFinit(sampleFreq);  
    HPFinit(sampleFreq);
    AHFinit(sampleFreq,northfreq);
}

//滤波后的数据
int EMGflitersupdata(int inputValue){
    int output=0;
    output = AHFupdate(inputValue);
    output = LPFupdate(output);
    output = HPFupdate(output);
    return output;
}
#endif