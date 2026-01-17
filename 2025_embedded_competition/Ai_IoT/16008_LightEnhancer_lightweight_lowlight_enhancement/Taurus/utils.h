#ifndef Enhance_UTILS_H
#define Enhance_UTILS_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define Enhance_PRT(fmt...)   \
    do { \
        printf("[%s]-%d: ", __FUNCTION__, __LINE__); \
        printf(fmt); \
    } while (0)

#define Enhance_PAUSE()                                                      \
    do {                                                                    \
        printf("---------------press Enter key to exit!---------------\n"); \
        (void)getchar();                                                    \
    } while (0)
    
#define Enhance_CHECK_EXPR_RET(expr, ret, fmt...) \
    do {                                         \
        if (expr) {                              \
            Enhance_PRT(fmt);                     \
            return (ret);                        \
        }                                        \
    } while (0)

#define Enhance_CHECK_EXPR_RET_VOID(expr, fmt...) \
    do {                                         \
        if (expr) {                              \
            Enhance_PRT(fmt);                     \
            return;                              \
        }                                        \
    } while (0)

#define Enhance_CHECK_EXPR_GOTO(expr, label, fmt...) \
    do {                                            \
        if (expr) {                                 \
            Enhance_PRT(fmt);                        \
            goto label;                             \
        }                                           \
    } while (0)


int IntZoomTo(int n, double rate, double rateMin, double rateMax);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* End of #ifndef Enhance_UTILS_H */
