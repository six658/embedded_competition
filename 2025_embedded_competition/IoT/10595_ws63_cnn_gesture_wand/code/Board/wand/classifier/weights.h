#include "nnom.h"

/* Weights, bias and Q format */
#define TENSOR_CONV1D_2_KERNEL_0 {19, -6, -21, -20, 41, -48, -63, 22, 32, 77, 68, 13, 89, -36, -1, -42, 27, -40, -12, -24, 60, 34, 0, -49, 84, 18, 11, -26, -42, 68, 55, -11, 51, -26, -65, 61, -33, -63, 45, -27, 102, -16, -88, -31, 22, -11, -10, 60, -18, 7, -28, -66, -60, 56, -76, -26, 46, -21, 95, -18, 20, 88, -10, -52, 75, 53, 24, -27, -51, -16, -28, 70, -40, 65, 32, 81, 85, 33, -52, 13, 23, -28, -35, 49, -87, 45, 73, 21, -18, -28, -11, -32, -31, -32, -36, -35}

#define TENSOR_CONV1D_2_KERNEL_0_DEC_BITS {7}

#define TENSOR_CONV1D_2_BIAS_0 {0, -3, 5, 53, 77, -3, -34, 0, 46, -13, 36, -16, -25, 100, 13, 22, 0, -16, -4, 104, 57, 43, 0, 19, 59, 43, 8, 14, 68, 0, -9, -4}

#define TENSOR_CONV1D_2_BIAS_0_DEC_BITS {9}

#define CONV1D_2_BIAS_LSHIFT {4}

#define CONV1D_2_OUTPUT_RSHIFT {7}

#define TENSOR_CONV1D_3_KERNEL_0 {-19, -15, 36, 0, -23, -3, 33, 24, -11, 32, 30, 30, 41, -50, 46, 1, 3, -6, 28, -5, -40, 34, -4, 35, 4, 16, 32, 27, -1, -16, -7, 4, -8, 0, 44, -45, -54, 20, -9, 6, -31, 14, 22, 15, 39, -13, 10, 8, -5, 35, 14, -15, -37, -3, -1, 31, -15, -30, 34, 6, 37, -9, 3, -2, -19, 4, -3, -33, -33, -6, 27, -18, -26, -7, -16, 15, 9, -41, 26, -7, -26, 0, 2, -44, -44, 14, 1, 34, -7, 1, 16, -11, 26, 9, 13, 18, 13, 9, 4, -5, 21, 8, -21, -26, 6, -20, -25, -26, -12, -21, -6, -6, -20, -19, 23, -3, -7, -25, 23, -7, -7, -17, 5, -14, 18, 20, 18, 13, 9, 17, -7, -10, 22, -9, -21, -5, 0, 17, -2, 12, 3, -13, 2, 21, -8, 17, -20, -4, -10, -8, 22, 21, -23, -26, 8, 9, -17, 20, -23, 2, -8, 23, -18, 12, 14, 18, 22, 15, 8, -22, 22, -16, 8, 17, 20, -19, 14, 6, -7, 2, 2, -12, 14, 25, -23, 13, -1, -23, 20, -21, -20, 12, -3, -13, -24, 10, 8, 21, -10, 11, -16, 8, -20, 12, -10, 1, -5, 21, -4, 12, -22, -8, 1, 16, -3, 3, 25, -24, -21, 0, -7, 10, 0, 16, -14, 25, -2, 1, -22, 20, 3, -2, 20, 6, -1, -18, -25, 4, -8, -21, 5, -3, -11, -25, 7, -16, 23, -17, -12, -8, 2, 5, 16, -6, 22, 19, -21, -4, -17, -21, -20, 4, -26, 22, 12, 19, 16, -20, 24, 14, -10, 1, -22, -14, -4, -18, 16, 4, 3, 8, 21, 19, -13, 8, -16, 25, 1, -8, 3, -14, 34, -25, -52, 1, 39, -15, 2, 32, 8, 32, 30, -37, 9, 38, 25, 34, 2, -30, -33, 32, -13, 27, 5, 21, 18, 36, 46, -19, -8, 23, -25, -1, 4, -28, -29, -25, 3, -7, -4, 38, 17, 22, 12, -25, 44, -1, 21, 33, 30, -42, -37, 31, 16, 21, 26, -18, 12, 25, 12, -18, -12, -11, -5, 9, 12, -7, -33, 1, -10, -21, -11, 34, -19, 15, -3, -29, 29, 7, 26, 41, 13, -7, -42, 8, -25, -5, 9, -24, 42, 7, 28, -9, -8, -6, 4, 23, -9, 1, -2, 21, 25, -22, 11, 15, -19, 11, -1, -14, -13, 15, 6, -20, 19, 0, -25, -5, 17, -18, 3, 16, -21, 3, -20, 17, -4, -16, 19, -25, 17, -2, -17, -7, 2, 9, -22, 11, -4, -2, 6, -20, -3, -23, 22, -20, -1, 26, 0, -25, -23, 2, 3, 16, -2, 18, -21, 10, -4, -19, 24, -20, 1, 25, -6, -20, -1, 3, 13, -21, -21, -22, -16, 2, -2, 10, 7, -12, -22, 4, 0, 2, -18, -25, -5, -5, 14, 12, 3, 0, -3, 9, 24, 22, -14, -25, -12, 5, 15, -20, -2, -11, -23, -22, -17, -1, -10, -8, 1, -15, -16, -8, -7, -23, -12, -24, -4, -23, -23, 2, 17, 23, 5, -7, -25, -6, -1, 25, -2, -24, 19, 16, 23, -13, -8, -12, 3, 6, 6, -4, -14, 22, -5, 1, -7, 24, -16, 2, -6, -16, 9, -21, -19, -2, 26, -12, 24, 10, 9, -12, -11, 23, 16, -25, 4, 12, -6, 2, 21, -9, -22, 4, 7, -8, 10, -25, -10, 17, 23, -14, -3, -19, -17, -16, 21, -20, -15, -9, -19, -23, 20, -24, -20, -2, 16, 15, -3, 11, 12, 11, 0, -1, 20, 27, 15, 6, 23, 1, -12, 25, -20, -3, 23, -15, 8, 37, -2, -10, -22, -2, -3, -17, 3, -3, -28, 15, 40, -18, -34, 19, 24, 31, 21, -29, 46, 17, -23, -3, 45, -22, -29, 42, 20, 12, 14, 23, 33, 43, 24, 17, -2, -8, -1, 13, -3, -13, 6, -8, -6, 23, -26, 35, 18, 5, 31, -6, 23, 24, 11, 29, 8, -31, -38, 40, -5, 29, 35, 12, 11, -4, 14, 18, 5, -18, -2, -8, 17, 27, 8, 25, -9, 15, 33, -24, 6, -16, -28, 27, -6, -1, 7, -5, -4, 60, 14, 25, -13, 7, 43, 18, 36, 23, 24, -4, -6, -15, 18, -12, 7, 18, -12, -3, -17, -12, 2, -30, 3, -2, -1, 39, -39, 20, 2, -22, -16, 31, 62, 38, -21, -12, 7, 22, 10, -12, -10, 22, -18, -11, -13, 1, -4, 41, -4, 10, -29, 9, 43, 17, 12, -16, -49, 68, 2, -4, 4, -31, -34, 23, 63, -3, -9, 19, 38, 29, -7, -12, 25, 20, -20, -24, 22, -2, 5, -7, 19, -16, -9, 20, -18, -6, -19, -6, 7, 19, -3, -21, 15, 1, 18, -9, -27, -8, 0, 19, 13, -39, 35, -10, -17, 14, 24, -5, 12, -1, 18, -9, -31, 0, 10, 2, -33, 12, 8, 8, 4, 18, 18, -14, -4, 5, 12, -11, -26, -12, -21, -17, 29, -23, 23, -14, 35, -18, 13, 11, 14, 6, 34, -36, -26, 13, -3, -12, 5, 33, -12, 15, 21, -13, 23, 27, -2, 11, 30, 13, -10, -2, 10, 20, 33, -27, 22, 10, 31, 17, 18, 3, 25, -19, -18, -3, 35, -16, -9, -14, 39, 34, 45, 40, 45, -19, 4, 2, 19, 24, 31, -49, -14, -4, 17, 39, -26, 11, -6, 40, -8, -22, -15, 16, 19, -20, -7, -1, 18, 25, 33, 9, 40, 35, 5, 46, 26, -30, -6, 22, 15, 8, -7, -35, -21, -12, 25, 30, 25, 18, -9, 21, 26, -20, 22, -10, -12, -4, 22, -22, 13, -3, 40, 5, 28, 4, 30, 44, 14, -21, -18, 25, 16, 0, 4, -32, -42, 30, 9, 23, -7, 11, -9, 24, -1, 1, -11, -25, -5, -23, -20, 6, 35, -6, -9, 8, -1, -22, 20, 9, -20, 12, 11, -15, 17, -13, 8, 25, 13, 25, -7, -12, 24, 8, -17, -4, 4, -13, 3, -21, 17, 12, 25, -3, -10, -22, 5, -11, 23, -4, -15, -27, -51, 44, 7, -11, 9, -9, 1, 55, 30, 17, -6, -5, 36, -8, -15, -28, 2, 10, 15, 11, -24, -1, 18, 1, 7, -25, 12, -18, 31, 8, 9, -35, -18, 22, 10, -7, -18, -37, -26, 41, 39, 20, 0, -12, -9, 14, -16, -23, 7, 10, -2, 4, -7, -23, 17, -17, -7, -16, 20, -5, 5, 16, -16, -14, 9, -23, -15, -26, -4, -15, -3, -25, 9, 6, 14, -20, -15, 1, -1, 20, 15, -7, -17, 6, 6, 17, -20, 18, -14, -25, -25, -1, 11, 16, 23, 25, 21, 4, 2, 0, -6, 19, -12, -20, 10, 1, -25, 16, 23, -13, 18, -3, -26, 7, 16, 9, 6, -3, -17, 24, -14, -12, -24, -3, -19, -2, -19, -12, -17, -22, 11, -12, -20, 11, -10, -18, 2, 2, -16, 10, -16, 11, 22, -24, -22, 15, -12, -7, -2, -22, -3, 23, -10, 20, 1, 4, -2, -23, -7, -30, 10, 67, -26, -6, 22, -29, 9, 36, 40, 11, -17, -10, 1, 34, 33, -19, 5, 23, -6, -3, -1, 16, 28, 41, 3, -3, 0, -24, 8, -32, -4, -31, -23, 56, -38, -9, 0, -35, 6, 64, 48, 24, 12, 1, 42, 35, -6, 2, 18, -21, 13, -13, 4, 8, 21, 43, -43, 3, -9, 25, 24, 11, 22, -28, -46, 30, -7, 7, -22, 4, 15, 48, 47, 29, 17, 8, 42, 8, 12, -12, 25, -15, 17, 9, 19, 15, -28, -11, 65, 18, 27, 25, 29, -14, 27, -2, -18, -55, -26, -18, 25, 7, -33, -51, -28, -16, -10, -13, 7, 21, -1, -3, 0, -25, 19, 3, -4, 7, -29, 25, 16, 20, 17, 14, 53, -11, -2, 4, 25, -38, -28, 13, -18, 10, -15, -26, -15, 14, -13, 19, 4, -8, -27, 13, 0, -6, 9, -7, -22, -17, -7, 30, 43, -11, 4, -24, 45, 0, 36, 9, 0, 14, -17, 25, 16, 22, 10, 36, 34, -9, -18, 31, 6, 22, 2, -23, 4, -7, -25, 12, 24, 6, 21, -18, 8, 8, -7, 7, -12, 1, 19, -11, 30, -6, 28, 23, -24, 26, -2, -22, 11, -20, -10, -8, 27, 3, 11, -9, 24, -11, 24, 9, 2, -25, 23, -30, -32, 15, 12, 24, 17, 31, 2, -11, 24, -8, 27, 15, -13, 9, 0, -20, 4, -18, 0, 13, 27, -11, 10, -3, -10, 1, 7, 8, 16, -10, 27, -15, -14, 21, 14, -24, -32, 2, 22, 9, 16, -15, 8, 18, 15, 12, -19, 23, -10, 20, 11, 13, -10, -10, -9, 27, -22, -25, -2, -17, -5, -25, 33, -20, -59, 19, 27, 18, -28, 37, -15, 31, 17, -29, 25, 13, -6, 48, 14, -59, -22, -8, 14, 31, 12, -37, 43, 50, 37, -18, -10, 7, -16, -4, 1, -14, -29, -6, 25, -26, -34, 33, -15, 38, 50, -18, 36, -2, 20, 36, 48, -47, -29, 24, -25, 36, 6, -10, 19, 14, 24, -16, 19, 26, -13, 10, 23, -41, -56, -23, 4, -8, -40, 15, 28, 32, 9, -42, 40, 30, -25, 0, 26, -66, -12, -13, 10, 20, 27, -43, 7, 21, -1, -10, 2, -18}

#define TENSOR_CONV1D_3_KERNEL_0_DEC_BITS {7}

#define TENSOR_CONV1D_3_BIAS_0 {-33, -21, 0, 28, 0, -8, 28, 93, 46, 74, 107, 0, 67, 40, 3, -30}

#define TENSOR_CONV1D_3_BIAS_0_DEC_BITS {10}

#define CONV1D_3_BIAS_LSHIFT {3}

#define CONV1D_3_OUTPUT_RSHIFT {9}

#define TENSOR_DENSE_1_KERNEL_0 {38, 29, -20, -1, 19, -6, 6, -26, -27, -16, 43, 5, -29, 12, 14, 10, 9, 16, 34, 11, -25, 22, 27, 19, 15, 14, -1, -20, 23, 8, -37, -32, 18, 29, -46, -55, 21, 47, -57, -20, 44, -18, 2, -8, 6, 3, -12, -4, 12, 3, 27, -18, 9, 14, -15, 17, -22, 1, 36, 13, 16, -9, 2, 43, -1, 19, -19, -10, -15, 24, 2, -11, -26, 4, -17, 21, -30, -8, 7, 36, -3, 8, 12, 23, -1, -22, 17, 11, 23, 13, -25, -12, -19, 20, -6, -17, -15, -37, -23, 18, -40, 26, -48, -15, -18, 15, 10, 0, -10, 36, 16, 27, -35, 3, 3, -21, -1, 5, -8, 5, 23, 21, -11, -14, -18, -42, 5, 31, 30, 7, -26, 9, 8, -3, 23, -12, 1, 24, -9, 19, -18, 0, 21, 23, -23, 21, 35, -11, -17, 0, -7, -31, 20, 3, 22, 50, 6, 15, 39, 38, 29, -6, 27, -2, 32, -24, -8, 40, 11, 31, 26, 16, 17, 8, 12, -13, 36, 31, 14, -31, 24, -5, 18, -29, -10, 42, -13, -24, -29, -49, -12, -26, -3, -14, 20, 12, -35, -8, 27, 13, 22, 5, 9, 20, -4, -25, -2, -26, 23, -4, 36, 18, -22, 9, -14, 6, -5, 6, 10, 0, 20, -18, 23, 24, -3, 11, -23, -10, -10, 9, -29, 34, -7, 24, 19, 8, 9, -23, -1, -27, 56, 5, 12, -11, 3, 38, 0, -8, -4, 30, 11, -21, -11, 27, 12, -12, -38, -22, -11, 16, -15, -1, -11, 27, 24, 9, -40, -8, 17, -30, -10, 5, -3, -12, -8, -11, 21, 16, 4, -20, -13, 25, 38, 12, 17, 11, 5, 6, -34, -24, 1, -14, -25, -20, 27, 0, -7, 23, -15, -14, 19, 26, 27, 24, 38, -25, -29, 27, 33, -11, 1, -17, 3, -3, -33, -14, 33, -20, -15, -23, -7, 42, 6, 14, -5, -19, -20, 13, -16, -20, -3, 39, -30, -13, 26, -43, -12, -25, -27, 46, 19, -5, 37, -37, -20, -25, -23, -48, -29, 27, -26, 43, -27, 62, -15, -42, 9, -55, -56, 24, 5, 7, 25, -21, -6, 4, -23, 5, -11, 0, -28, 5, -4, 57, 34, -22, -10, 12, -6, 48, -1, 23, 24, -61, -5, 40, -23, -14, 38, -7, -16, -10, 5, -25, -25, 15, 18, 14, -1, -35, 13, 6, -8, 15, 25, -28, 40, -5, -6, -17, 9, -38, -10, -11, -27, 28, -5, 29, 20, -11, -29, 2, -40, 2, -13, 0, 19, 3, 27, 13, 7, -24, 6, -9, 19, 24, -22, 47, -14, -9, 29, -20, 4, 26, -19, 17, 20, -23, 13, 22, 19, 23, -6, -10, 22, 18, 28, 10, -4, -10, -3, 12, 10, -14, -23, -2, 8, -23, 1, 10, 12, 16, -26, 21, 6, -13, 17, 4, -16, 16, -4, 28, 7, 16, 1, 23, 24, 26, 18, -3, -26, 30, 11, -3, 22, 0, 28, -1, 22, 1, -23, 8, 16, 29, 28, -12, 26, -17, -23, -20, 27, 13, 6, -34, -5, 17, -23, 1, -18, 26, 20, -3, -8, 7, 9, -20, 5, -10, -18, -20, -11, -11, -23, -10, 15, 29, 13, -24, -10, -12, 7, 28, 50, -42, 21, 26, 24, -10, 0, -28, 13, -11, -18, 8, -21, 15, 18, 23, -22, 23, -11, 41, 21, -1, 14, -9, -27, 2, -26, -14, -2, -24, -6, 20, 6, -11, -24, -12, -16, -10, -3, -15, 29, -26, 17, 27, -16, 26, 23, -10, -24, 10, -29, -15, -8, 18, 3, 11, 13, 20, 24, 25, -6, 15, 26, 16, -11, -10, 5, -1, -16, 21, -11, -2, 47, 11, -4, 5, 28, 6, -11, 9, -16, 27, -24, 5, 23, -24, 7, 35, 17, 21, -9, 24, 3, -19, 32, -22, -27, -7, 1, 8, -3, 26, -22, 18, -15, 30, 3, -27, -20, 28, -25, -18, 3, 14, -3, -15, 19, 28, -2, -25, 8, -6, 6, -8, -27, 4, -24, 14, -5, -15, -18, 12, 13, -9, -3, 16, -12, 22, -17, 20, 4, 24, 32, -25, -8, -11, -24, 30, -30, -5, 1, -20, 19, 9, 26, -21, 21, 5, 23, -5, -22, -8, -28, 14, -16, -7, -19, 21, -12, 13, -1, -8, 15, -5, 10, -5, 11, 26, -16, 27, -22, 24, 6, -27, -8, 7, 25, 2, 28, -12, 1, 9, -28, 39, 19, 12, 26, 3, 32, -21, -14, 26, 7, -28, 13, 2, 19, 12, -2, -9, -11, 33, 28, -4, -35, 2, 25, -27, 12, 15, -18, 21, 13, 19, -35, -33, 23, 15, 24, -7, -19, -9, 27, 28, 20, -8, 16, -14, -11, -13, 31, -32, 10, -20, 2, -16, 13, 23, 13, 20, 12, -18, -13, 46, -11, -26, -8, 24, -10, -4, -9, -6, 0, 9, -40, -12, -27, 5, -4, -12, 32, 0, 3, -25, -18, 45, -1, -31, 1, 15, 10, 18, 8, 17, -9, 4, 23, -25, 21, 8, 10, -10, -11, 11, -11, -10, -28, -17, 4, -8, -4, 5, -10, 27, -9, -13, 6, 22, -13, -5, 7, -8, 29, 22, -20, -25, -21, 7, 19, 2, -22, -3, -17, -5, -14, -22, 19, 7, -4, -1, 17, 25, -19, 18, -12, -32, 27, 29, -10, 17, -1, -7, -38, 4, 9, -14, 0, 15, 5, -25, -39, 21, -9, -8, -27, -7, -4, 24, -2, 25, 25, -7, 10, -3, -19, -36, 5, -15, 19, -26, 12, 13, -26, 17, 2, 22, 6, -27, 23, 2, 3, 13, 25, 29, -4, 14, -9, -20, -1, 24, 12, 5, 19, -7, 0, -26, -25, 6, 15, -20, -7, 13, 25, 19, -4, -5, -37, 27, 6, -23, -28, 8, -3, 0, 10, 24, -9, -15, 37, -5, 7, -23, 14, 2, 17, -20, -8, 11, 32, 9, -11, -15, 36, -6, -10, 7, 27, 13, 24, 16, 21, -31, -26, 28, 14, 39, 25, -5, -21, -3, -34, 18, 3, 46, 54, -37, -20, 30, 34, -20, -15, 15, 28, 9, -26, 4, -10, 51, -13, 11, -34, 37, -11, -9, 44, -4, 7, -24, -7, -34, 14, -46, -31, 16, 22, -17, 12, 16, 11, -25, -24, 19, -19, 28, -2, -9, 30, -6, 11, -15, -4, 4, 11, -19, 29, -32, -7, 17, 36, 43, -1, 14, 11, 12, 6, 2, 20, 41, -17, 16, -5, 6, 30, 7, 26, 19, 33, -2, -14, -17, 46, 20, -12, 34, -26, -4, 32, 22, 6, -12, -24, 20, 27, 11, 3, -27, 19, 16, -4, 14, 14, 22, -3, -10, 3, -14, 24, -33, 23, -25, -3, 5, -28, -17, -18, 20, -13, 11, 4, 6, -17, 21, 23, 39, 12, -24, 4, -4, 8, -29, -13, 0, -11, 14, 35, -9, 47, 5, 12, 18, 22, 18, -17, -27, -5, 23, 24, 25, 21, -12, 2, -22, 0, 39, -13, -22, 15, 15, -12, -7, -16, -17, -25, -22, -29, 21, -19, -26, -15, 20, 17, -26, 12, -17, -4, 8, 9, -28, 7, 17, -5, 27, -16, 32, -1, -11, -36, 48, 15, -27, -21, -8, -22, 0, -41, 10, -30, 4, -23, 24, -8, 12, 1, -2, 2, -8, -27, 0, -10, 19, 15, -3, -22, 0, -20, 7, 41, -3, -14, -5, 4, -4, -21, 16, 7, -1, -22, 22, -2, -1, 6, 29, 5, -7, -6, 33, 25, 31, -8, -21, 26, 12, -11, 34, -8, 3, 25, 17, 27, 25, -51, 28, -16, -24, -51, 57, 37, 17, -32, 13, 30, -20, -36, -3, 26, 16, -25, 0, 39, -5, -13, 27, -11, -25, 35, 20, -39, 41, -8, -8, 4, 45, 11, -5, -3, -24, 25, -33, -4, -3, -17, -8, -18, 26, -28, -7, 13, -9, 16, 12, 11, 14, 12, -9, 2, -27, 35, -2, -8, 9, -37, -2, -24, 8, -46, 20, -21, -22, 42, -37, 3, 16, -42, 20, -66, -11, 52, -22, -8, 8, -22, 16, -33, 3, -10, -5, -33, -8, 25, 11, 25, -45, -30, -19, 29, -29, 51, -15, 17, -9, -14, 7, 27, -17, 6, -15, -9, 27, -25, -14, -20, -19, 23, 3, -15, 6, -27, 9, -18, 16, -3, -18, 17, -26, -35, -11, -27, -17, -29, 10, 28, -17, -22, -15, -22, 27, -11, -1, 17, 18, 39, -3, -5, -31, 28, -15, -18, -3, 4, -26, -27, -20, -18, 5, -23, -13, 3, -1, 0, -31, 18, -32, -16, -13, 21, 4, 25, 5, 14, -10, -12, -10, -1, 3, -5, -3, 11, -2, -7, -19, -8, 37, 12, 16, -21, -22, -11, -23, 35, 5, -12, -16, -23, 20, -14, -18, -31, -40, 0, 15, -7, 17, 53, 9, 10, -10, 25, -3, 24, -16, 5, 3, 12, -15, 11, 10, -26, -12, -28, -16, -19, 33, -20, -25, 4, 11, -33, 1, 36, 37, 3, -10, 17, 19, 41, 11, 25, 5, 28, -18, 21, 4, 10, -25, 38, 2, 13, 19, -7, 8, -18, 14, 29, -25, 7, -29, 18, 4, 18, 5, 20, -39, 39, -23, 9, 26, -10, 22, 22, -20, -10, -7, 3, 15, 22, -28, -6, 21, -4, -25, 17, -20, -5, -5, 31, 14, 3, -3, -14, 0, -32, -2, 1, 11, -39, 14, -21, -24, 9, 31, -20, 21, 8, -25, -10, 22, -25, 19, 9, -17, 24, 17, -22, 22, 19, 22, -30, 7, 6, 1, 43, -24, -20, 8, 50, -30, -8, -21, 48, -27, -8, 37, 31, -57, -26, -27, -16, -15, -14, 19, -19, -4, 36, -14, 3, 23, 41, -46, 19, -22, 12, 11, 9, -10, -33, 8, 1, -1, 6, 20, -5, 29, -27, -14, 22, -21, 15, 4, 29, 10, -26, 14, 1, -9, 14, -26, 12, -5, -7, 5, -6, -10, -1, -1, -9, -3, -26, -20, -16, -34, 1, 0, -1, 6, -11, 8, 36, -17, 7, -12, -28, 24, -23, 15, -15, 18, -27, -19, 17, 31, 16, -36, 13, 26, 5, 9, 27, 5, 0, -8, -6, 43, -11, 24, 13, -1, -26, 44, -24, -7, 6, 6, 9, 46, -27, -18, -10, 6, 27, 2, 21, 25, -23, 25, 14, 40, 9, 10, -38, -14, 16, -26, 1, -19, -14, 9, -17, -1, -20, 15, 15, -56, 20, 24, -1, 0, 19, 26, -10, -3, -18, -43, 14, 19, -7, -32, 6, 0, 20, 8, 1, 5, 17, -12, -12, 31, 6, 27, -8, 1, 25, 0, 10, -22, -17, 25, 16, -16, 3, -14, 11, -5, 14, -25, 20, 9, 27, 16, 26, 33, 30, 9, -1, -37, 13, -26, -62, -20, 7, 8, -12, 21, 3, 30, -42, 14, -25, -22, -20, 27, 6, -19, 16, -22, 20, -35, -13, 15, -32, 14, 28, 9, 31, -16, -22, -12, -18, -44, 4, 12, -8, 9, 23, -5, -15, -16, 29, -18, -5, -23, 40, -30, -6, 8, 30, 13, -15, -22, -6, 13, 1, -29, 29, -28, -21, -26, 33, 27, 11, -3, -9, 18, 20, 4, 6, 45, -7, -10, -42, 5, 0, -24, 19, -3, -29, 13, -28, -4, 12, 18, 20, -9, -6, 0, 7, 24, -32, -3, 34, -22, -46, 10, 30, -33, -46, 33, 8, 29, -22, 12, -5, -20, -4, 9, -10, 11, 24, 6, -1, -9, -1, -8, -33, 0, -6, -17, 22, -18, 28, -17, 19, 4, -12, 17, 43, 48, -9, 13, 3, -6, 32, 19, 35, 5, -43, -2, 7, -26, -5, -29, 12, 17, 31, -11, 0, 21, 15, 42, 22, 0, -24, -4, -20, 19, -25, 7, -30, 11, 38, 9, 9, -21, 34, 9, -27, -16, 12, 29, 11, 12, -17, -13, -10, 3, 25, 1, -12, 23, 22, -8, 11, 21, 19, 25, -45, -7, -21, -28, -9, 62, 9, -9, -49, 17, 33, -23, 39, 8, 9, 12, -2, 28, 11, -11, -9, -12, -39, 49, 22, 18, 12, 17, 9, -18, 18, -26, 4, 18, 7, 13, -5, -6, 1, 8, 7, 0, 38, -1, 5, 17, -5, -7, 1, 11, 24, -15, 3, -23, -9, 6, 16, -14, -3, -24, 43, -17, -4, 24, -46, 45, -1, -24, -28, 54, 9, -5, 3, -21, 39, -4, 52, 4, -21, -6, 19, -5, 6, 13, -1, 9, -16, -11, -16, -28, 24, -3, 5, -19, 7, -20, 20, 19, 10, 8, 46, -40, 29, -27, -14, 15, 31, -26, 3, -4, 2, 16, 8, 8, 3, -6, 16, -13, 6, -8, -8, -8, 26, -24, -14, -1, -10, 17, -2, 22, -10, -19, 6, 3, 36, 18, 21, 21, -2, -8, -10, 27, 5, -25, -2, 29, 23, 10, 2, 7, -34, 53, 14, 19, 7, 38, 39, -19, -37, 3, 19, -41, -13, 14, -3, -24, -7, -18, 3, 0, -1, 9, -22, -13, -28, -13, 13, -28, 29, -3, 13, 11, -28, 6, -8, 26, -20, -20, -18, 10, -5, -16, 2, 37, -12, 26, -42, -28, 38, -29, -1, -21, 36, -9, 13, -17, -6, 29, -2, -1, 28, 44, -16, -5, 0, -4, -10, 0, -12, -6, -16, 29, -44, 11, 22, 15, -25, 16, -19, 43, -6, 10, -21, -15, 18, 2, -2, 3, 25, 25, -3, -1, 20, -21, 14, 5, -26, 26, 21, 11, -22, 4, -6, 36, 5, 6, 5, 7, -25, -15, -43, 42, -1, 10, 47, -13, 24, -5, -31, -12, 2, -17, 9, 17, 40, -11, -1, -8, -24, 33, -18, 20, -23, 40, -1, 6, 9, 27, -9, 14, -16, 30, 43, -4, -17, -34, 22, -11, -4, 15, -25, 9, -14, -8, -7, -32, -28, 16, -22, -14, 22, 3, 27, -23, -4, -25, 1, 20, -26, -25, 8, -1, 13, 29, 28, -1, -9, -46, 23, 19, -10, -22, 46, -43, -4, 22, -13, -17, -18, 32, -14, -10, 13, 9, 27, -29, -19, 5, 5, -17, -2, 14, -13, 17, 36, 32, -20, -5, 17, -23, -9, -24, -29, 18, 14, -9, 16, 7, -27, -19, -10, 11, 5, -31, 13, 8, 12, 9, -4, 10, 6, -15, 1, -22, 50, 18, 12, -5, 3, -34, -17, -4, 17, 26, -11, -29, 18, -53, 21, 11, -8, 27, 28, -9, -1, -1, 31, 13, 22, -5, 3, -47, -7, 22, 15, 3, 12, -25, -18, -21, -8, -25, 30, 39, 13, 22, 40, 29, -6, 3, -23, 28, 12, 7, -13, 1, 34, 18, 14, 20, -7, 36, 12, -24, -15, 18, 8, 7, 6, -13, 14, -10, -40, 30, 25, 20, 49, -9, 26, 21, -47, 16, -24, 32, -22, -20, 0, -11, -11, 29, 10, 5, -16, -7, -28, -17, 31, -4, 32, 16, 3, 26, -23, 21, 30, 2, -1, 34, -1, -14, -12, 16, 25, -23, 2, -5, -19, 32, -8, -9, 30, 34, -13, 16, -21, -2, 27, -9, -14, 12, -18, 24, 38, -15, 12, 18, -50, 17, 26, 29, -5, 0, 20, 25, -40, -19, -25, -24, -17, 5, 12, -16, -2, -9, 6, 7, 13, -7, -50, 28, -8, 20, -13, -9, 6, 45, 17, 1, 28, 0, -14, -22, -11, -9, -7, -43, 13, -8, -17, 6, -10, -26, -25, -5, 23, -34, 11, -6, 3, 10, 17, -27, 4, -2, -9, 0, 22, 21, 16, 4, -12, 25, 4, 11, 7, 41, 12, -5, -55, 37, -10, 2, 4, 1, -6, -32, 20, -1, -20, 9, 8, -15, -4, 9, 21, 12, 16, -26, 22, 19, -11, 26, 46, -14}

#define TENSOR_DENSE_1_KERNEL_0_DEC_BITS {7}

#define TENSOR_DENSE_1_BIAS_0 {19, 16, -28, 2, -5, 11, 27, 13, 0, -1, -4, -7, 54, 49, 28, -23, 3, -23, 20, -14, 19, 0, -8, -24, -20, 1, 19, 67, 79, 11, 34, 15}

#define TENSOR_DENSE_1_BIAS_0_DEC_BITS {10}

#define DENSE_1_BIAS_LSHIFT {1}

#define DENSE_1_OUTPUT_RSHIFT {8}

#define TENSOR_DENSE_2_KERNEL_0 {-68, -5, -12, 39, 32, -22, 45, 14, -57, -19, -42, 12, -10, 54, -72, -63, 49, 31, 24, 60, 0, 39, 50, 7, 7, 45, -39, -36, -24, -24, -57, -30, 15, -10, 69, -59, 14, 10, 32, -7, -51, 49, -20, -4, 7, 16, -55, 21, 4, -74, 32, 36, -48, 49, -10, 52, -60, 9, -7, -22, -50, 47, 39, -59, -7, 2, -6, -68, 47, -52, 52, -96, 28, -37, 57, -16, -17, 14, -11, -44, -43, -3, 36, -43, 57, -29, 39, -93, 50, 37, -2, 44, -65, -67, 36, -73, 57, 19, 6, -31, 23, -64, -75, -40, -66, 48, -38, -40, 15, 35, -2, 16, -64, -26, 53, -45, -66, 28, -3, -5, 17, -72, -44, -70, 4, -33, 62, -11, -77, -57, -16, -55, -20, -79, -27, 64, -2, 11, 23, 46, -42, 11, -66, 60, -69, -2, 71, -17, -31, 16, 1, -46, -59, 27, -28, 51, 14, 4, 48, -36}

#define TENSOR_DENSE_2_KERNEL_0_DEC_BITS {7}

#define TENSOR_DENSE_2_BIAS_0 {0, -4, -5, 4, 3}

#define TENSOR_DENSE_2_BIAS_0_DEC_BITS {7}

#define DENSE_2_BIAS_LSHIFT {0}

#define DENSE_2_OUTPUT_RSHIFT {3}


/* output q format for each layer */
#define INPUT_2_OUTPUT_DEC 6
#define INPUT_2_OUTPUT_OFFSET 0
#define CONV1D_2_OUTPUT_DEC 6
#define CONV1D_2_OUTPUT_OFFSET 0
#define MAX_POOLING1D_OUTPUT_DEC 6
#define MAX_POOLING1D_OUTPUT_OFFSET 0
#define CONV1D_3_OUTPUT_DEC 4
#define CONV1D_3_OUTPUT_OFFSET 0
#define MAX_POOLING1D_1_OUTPUT_DEC 4
#define MAX_POOLING1D_1_OUTPUT_OFFSET 0
#define FLATTEN_1_OUTPUT_DEC 4
#define FLATTEN_1_OUTPUT_OFFSET 0
#define DENSE_1_OUTPUT_DEC 3
#define DENSE_1_OUTPUT_OFFSET 0
#define DENSE_2_OUTPUT_DEC 7
#define DENSE_2_OUTPUT_OFFSET 0
#define SOFTMAX_1_OUTPUT_DEC 8
#define SOFTMAX_1_OUTPUT_OFFSET 0

/* bias shift and output shift for none-weighted layer */

/* tensors and configurations for each layer */
static int8_t nnom_input_data[300] = {0};

const nnom_shape_data_t tensor_input_2_dim[] = {100, 3};
const nnom_qformat_param_t tensor_input_2_dec[] = {6};
const nnom_qformat_param_t tensor_input_2_offset[] = {0};
const nnom_tensor_t tensor_input_2 = {
    .p_data = (void*)nnom_input_data,
    .dim = (nnom_shape_data_t*)tensor_input_2_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_input_2_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_input_2_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 2,
    .bitwidth = 8
};

const nnom_io_config_t input_2_config = {
    .super = {.name = "input_2"},
    .tensor = (nnom_tensor_t*)&tensor_input_2
};
const int8_t tensor_conv1d_2_kernel_0_data[] = TENSOR_CONV1D_2_KERNEL_0;

const nnom_shape_data_t tensor_conv1d_2_kernel_0_dim[] = {1, 3, 32};
const nnom_qformat_param_t tensor_conv1d_2_kernel_0_dec[] = TENSOR_CONV1D_2_KERNEL_0_DEC_BITS;
const nnom_qformat_param_t tensor_conv1d_2_kernel_0_offset[] = {0};
const nnom_tensor_t tensor_conv1d_2_kernel_0 = {
    .p_data = (void*)tensor_conv1d_2_kernel_0_data,
    .dim = (nnom_shape_data_t*)tensor_conv1d_2_kernel_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_conv1d_2_kernel_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_conv1d_2_kernel_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 3,
    .bitwidth = 8
};
const int8_t tensor_conv1d_2_bias_0_data[] = TENSOR_CONV1D_2_BIAS_0;

const nnom_shape_data_t tensor_conv1d_2_bias_0_dim[] = {32};
const nnom_qformat_param_t tensor_conv1d_2_bias_0_dec[] = TENSOR_CONV1D_2_BIAS_0_DEC_BITS;
const nnom_qformat_param_t tensor_conv1d_2_bias_0_offset[] = {0};
const nnom_tensor_t tensor_conv1d_2_bias_0 = {
    .p_data = (void*)tensor_conv1d_2_bias_0_data,
    .dim = (nnom_shape_data_t*)tensor_conv1d_2_bias_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_conv1d_2_bias_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_conv1d_2_bias_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 1,
    .bitwidth = 8
};

const nnom_qformat_param_t conv1d_2_output_shift[] = CONV1D_2_OUTPUT_RSHIFT;
const nnom_qformat_param_t conv1d_2_bias_shift[] = CONV1D_2_BIAS_LSHIFT;
const nnom_conv2d_config_t conv1d_2_config = {
    .super = {.name = "conv1d_2"},
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .weight = (nnom_tensor_t*)&tensor_conv1d_2_kernel_0,
    .bias = (nnom_tensor_t*)&tensor_conv1d_2_bias_0,
    .output_shift = (nnom_qformat_param_t *)&conv1d_2_output_shift, 
    .bias_shift = (nnom_qformat_param_t *)&conv1d_2_bias_shift, 
    .filter_size = 32,
    .kernel_size = {1},
    .stride_size = {1},
    .padding_size = {0, 0},
    .dilation_size = {1},
    .padding_type = PADDING_VALID
};

const nnom_pool_config_t max_pooling1d_config = {
    .super = {.name = "max_pooling1d"},
    .padding_type = PADDING_VALID,
    .output_shift = 0,
    .kernel_size = {3},
    .stride_size = {3},
    .num_dim = 1
};
const int8_t tensor_conv1d_3_kernel_0_data[] = TENSOR_CONV1D_3_KERNEL_0;

const nnom_shape_data_t tensor_conv1d_3_kernel_0_dim[] = {3, 32, 16};
const nnom_qformat_param_t tensor_conv1d_3_kernel_0_dec[] = TENSOR_CONV1D_3_KERNEL_0_DEC_BITS;
const nnom_qformat_param_t tensor_conv1d_3_kernel_0_offset[] = {0};
const nnom_tensor_t tensor_conv1d_3_kernel_0 = {
    .p_data = (void*)tensor_conv1d_3_kernel_0_data,
    .dim = (nnom_shape_data_t*)tensor_conv1d_3_kernel_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_conv1d_3_kernel_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_conv1d_3_kernel_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 3,
    .bitwidth = 8
};
const int8_t tensor_conv1d_3_bias_0_data[] = TENSOR_CONV1D_3_BIAS_0;

const nnom_shape_data_t tensor_conv1d_3_bias_0_dim[] = {16};
const nnom_qformat_param_t tensor_conv1d_3_bias_0_dec[] = TENSOR_CONV1D_3_BIAS_0_DEC_BITS;
const nnom_qformat_param_t tensor_conv1d_3_bias_0_offset[] = {0};
const nnom_tensor_t tensor_conv1d_3_bias_0 = {
    .p_data = (void*)tensor_conv1d_3_bias_0_data,
    .dim = (nnom_shape_data_t*)tensor_conv1d_3_bias_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_conv1d_3_bias_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_conv1d_3_bias_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 1,
    .bitwidth = 8
};

const nnom_qformat_param_t conv1d_3_output_shift[] = CONV1D_3_OUTPUT_RSHIFT;
const nnom_qformat_param_t conv1d_3_bias_shift[] = CONV1D_3_BIAS_LSHIFT;
const nnom_conv2d_config_t conv1d_3_config = {
    .super = {.name = "conv1d_3"},
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .weight = (nnom_tensor_t*)&tensor_conv1d_3_kernel_0,
    .bias = (nnom_tensor_t*)&tensor_conv1d_3_bias_0,
    .output_shift = (nnom_qformat_param_t *)&conv1d_3_output_shift, 
    .bias_shift = (nnom_qformat_param_t *)&conv1d_3_bias_shift, 
    .filter_size = 16,
    .kernel_size = {3},
    .stride_size = {3},
    .padding_size = {0, 0},
    .dilation_size = {1},
    .padding_type = PADDING_VALID
};

const nnom_pool_config_t max_pooling1d_1_config = {
    .super = {.name = "max_pooling1d_1"},
    .padding_type = PADDING_VALID,
    .output_shift = 0,
    .kernel_size = {2},
    .stride_size = {2},
    .num_dim = 1
};

const nnom_flatten_config_t flatten_1_config = {
    .super = {.name = "flatten_1"}
};
const int8_t tensor_dense_1_kernel_0_data[] = TENSOR_DENSE_1_KERNEL_0;

const nnom_shape_data_t tensor_dense_1_kernel_0_dim[] = {80, 32};
const nnom_qformat_param_t tensor_dense_1_kernel_0_dec[] = TENSOR_DENSE_1_KERNEL_0_DEC_BITS;
const nnom_qformat_param_t tensor_dense_1_kernel_0_offset[] = {0};
const nnom_tensor_t tensor_dense_1_kernel_0 = {
    .p_data = (void*)tensor_dense_1_kernel_0_data,
    .dim = (nnom_shape_data_t*)tensor_dense_1_kernel_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_dense_1_kernel_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_dense_1_kernel_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 2,
    .bitwidth = 8
};
const int8_t tensor_dense_1_bias_0_data[] = TENSOR_DENSE_1_BIAS_0;

const nnom_shape_data_t tensor_dense_1_bias_0_dim[] = {32};
const nnom_qformat_param_t tensor_dense_1_bias_0_dec[] = TENSOR_DENSE_1_BIAS_0_DEC_BITS;
const nnom_qformat_param_t tensor_dense_1_bias_0_offset[] = {0};
const nnom_tensor_t tensor_dense_1_bias_0 = {
    .p_data = (void*)tensor_dense_1_bias_0_data,
    .dim = (nnom_shape_data_t*)tensor_dense_1_bias_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_dense_1_bias_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_dense_1_bias_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 1,
    .bitwidth = 8
};

const nnom_qformat_param_t dense_1_output_shift[] = DENSE_1_OUTPUT_RSHIFT;
const nnom_qformat_param_t dense_1_bias_shift[] = DENSE_1_BIAS_LSHIFT;
const nnom_dense_config_t dense_1_config = {
    .super = {.name = "dense_1"},
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .weight = (nnom_tensor_t*)&tensor_dense_1_kernel_0,
    .bias = (nnom_tensor_t*)&tensor_dense_1_bias_0,
    .output_shift = (nnom_qformat_param_t *)&dense_1_output_shift,
    .bias_shift = (nnom_qformat_param_t *)&dense_1_bias_shift
};
const int8_t tensor_dense_2_kernel_0_data[] = TENSOR_DENSE_2_KERNEL_0;

const nnom_shape_data_t tensor_dense_2_kernel_0_dim[] = {32, 5};
const nnom_qformat_param_t tensor_dense_2_kernel_0_dec[] = TENSOR_DENSE_2_KERNEL_0_DEC_BITS;
const nnom_qformat_param_t tensor_dense_2_kernel_0_offset[] = {0};
const nnom_tensor_t tensor_dense_2_kernel_0 = {
    .p_data = (void*)tensor_dense_2_kernel_0_data,
    .dim = (nnom_shape_data_t*)tensor_dense_2_kernel_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_dense_2_kernel_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_dense_2_kernel_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 2,
    .bitwidth = 8
};
const int8_t tensor_dense_2_bias_0_data[] = TENSOR_DENSE_2_BIAS_0;

const nnom_shape_data_t tensor_dense_2_bias_0_dim[] = {5};
const nnom_qformat_param_t tensor_dense_2_bias_0_dec[] = TENSOR_DENSE_2_BIAS_0_DEC_BITS;
const nnom_qformat_param_t tensor_dense_2_bias_0_offset[] = {0};
const nnom_tensor_t tensor_dense_2_bias_0 = {
    .p_data = (void*)tensor_dense_2_bias_0_data,
    .dim = (nnom_shape_data_t*)tensor_dense_2_bias_0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_dense_2_bias_0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_dense_2_bias_0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 1,
    .bitwidth = 8
};

const nnom_qformat_param_t dense_2_output_shift[] = DENSE_2_OUTPUT_RSHIFT;
const nnom_qformat_param_t dense_2_bias_shift[] = DENSE_2_BIAS_LSHIFT;
const nnom_dense_config_t dense_2_config = {
    .super = {.name = "dense_2"},
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .weight = (nnom_tensor_t*)&tensor_dense_2_kernel_0,
    .bias = (nnom_tensor_t*)&tensor_dense_2_bias_0,
    .output_shift = (nnom_qformat_param_t *)&dense_2_output_shift,
    .bias_shift = (nnom_qformat_param_t *)&dense_2_bias_shift
};

const nnom_softmax_config_t softmax_1_config = {
    .super = {.name = "softmax_1"}
};
static int8_t nnom_output_data[5] = {0};

const nnom_shape_data_t tensor_output0_dim[] = {5};
const nnom_qformat_param_t tensor_output0_dec[] = {SOFTMAX_1_OUTPUT_DEC};
const nnom_qformat_param_t tensor_output0_offset[] = {0};
const nnom_tensor_t tensor_output0 = {
    .p_data = (void*)nnom_output_data,
    .dim = (nnom_shape_data_t*)tensor_output0_dim,
    .q_dec = (nnom_qformat_param_t*)tensor_output0_dec,
    .q_offset = (nnom_qformat_param_t*)tensor_output0_offset,
    .qtype = NNOM_QTYPE_PER_TENSOR,
    .num_dim = 1,
    .bitwidth = 8
};

const nnom_io_config_t output0_config = {
    .super = {.name = "output0"},
    .tensor = (nnom_tensor_t*)&tensor_output0
};
/* model version */
#define NNOM_MODEL_VERSION (10000*0 + 100*4 + 3)

/* nnom model */
static nnom_model_t* nnom_model_create(void)
{
	static nnom_model_t model;
	nnom_layer_t* layer[10];

	check_model_version(NNOM_MODEL_VERSION);
	new_model(&model);

	layer[0] = input_s(&input_2_config);
	layer[1] = model.hook(conv2d_s(&conv1d_2_config), layer[0]);
	layer[2] = model.hook(maxpool_s(&max_pooling1d_config), layer[1]);
	layer[3] = model.hook(conv2d_s(&conv1d_3_config), layer[2]);
	layer[4] = model.hook(maxpool_s(&max_pooling1d_1_config), layer[3]);
	layer[5] = model.hook(flatten_s(&flatten_1_config), layer[4]);
	layer[6] = model.hook(dense_s(&dense_1_config), layer[5]);
	layer[7] = model.hook(dense_s(&dense_2_config), layer[6]);
	layer[8] = model.hook(softmax_s(&softmax_1_config), layer[7]);
	layer[9] = model.hook(output_s(&output0_config), layer[8]);
	model_compile(&model, layer[0], layer[9]);
	return &model;
}
