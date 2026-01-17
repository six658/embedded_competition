/*
 * PID Controller Implementation in C
 * 
 * Created by Joshua Saxby (aka @saxbophone) on 1 Jan, 2016
 * 
 * My own attempt at implementing the PID algorithm in some (hopefully) clean, understandable C.
 *
 * See LICENSE for licensing details.
 */

// protection against multiple includes
#ifndef PID_H
#define PID_H

#ifdef __cplusplus
extern "C"{
#endif


    typedef struct pid_calibration {
        /*
         * struct PID_Calibration
         * 
         * Struct storing calibrated PID constants for a PID Controller     (为PID控制器存储校准过的PID常数的结构)
         * These are used for tuning the algorithm and the values they take are
         * dependent upon the application - (in other words, YMMV...)   (这些用于调整算法和它们所取的值取决于应用程序)
         */
        double kp; // Proportional gain
        double ki; // Integral gain
        double kd; // Derivative gain
    } PID_Calibration;


    typedef struct pid_state {
        /*
         * struct PID_State
         * 
         * Struct storing the current state of a PID Controller.(存储PID控制器当前状态)
         * This is used as the input value to the PID algorithm function, which also
         * returns a PID_State struct reflecting the adjustments suggested by the algorithm.(这是用作PID算法函数的输入值，它也返回一个PID_State结构体，反映算法建议的调整。)
         * 
         * NOTE: The output field in this struct is set by the PID algorithm function, and
         * is ignored in the actual calculations.(该结构体中的输出字段由PID算法函数设置，且在实际计算中被忽略。)
         */
        double actual; // The actual reading as measured    (测量的实际读数)
        double target; // The desired reading   (理想读数)
        double time_delta; // Time since last sample/calculation - should be set when updating state（更新状态时应设置自上次采样/计算以来的时间）
        // The previously calculated error between actual and target (zero initially)
        double previous_error;  //(前期计算的实际与目标误差(初始为零))
        double integral; // Sum of integral error over time (积分误差随时间的总和)
        double output; // the modified output value calculated by the algorithm, to compensate for error (修正后的输出值由算法计算，对误差进行补偿)
    } PID_State;


    /*
     * PID Controller Algorithm implementation(PID控制器算法实现)
     * 
     * Given a PID calibration for the P, I and D values and a PID_State for the current
     * state of the PID controller, calculate the new state for the PID Controller and set
     * the output state to compensate for any error as defined by the algorithm
     */
    //给定P, I和D值的PID校准和电流的PID_State状态，计算PID控制器的新状态并设置补偿算法定义的任何错误的输出状态
    PID_State pid_iterate(PID_Calibration calibration, PID_State state);

    void pidpwm1(float lux, float temp, float humi);


#ifdef __cplusplus
} // extern "C"
#endif

// end of header
#endif
