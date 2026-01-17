#ifndef ALGORITHM_H_
#define ALGORITHM_H_

#include <stdint.h>

//#define true 1
//#define false 0
#define FS 100
#define BUFFER_SIZE  (FS* 5) 
#define HR_FIFO_SIZE 7
#define MA4_SIZE  4 // DO NOT CHANGE
#define HAMMING_SIZE  5// DO NOT CHANGE
//#define min(x,y) ((x) < (y) ? (x) : (y))

extern const uint16_t auw_hamm[31]; //Hamm=  long16(512* hamming(5)');
//uch_spo2_table is computed as  -45.060*ratioAverage* ratioAverage + 30.354 *ratioAverage + 94.845 ;
extern const uint8_t uch_spo2_table[184] ;
extern uint32_t MAX_an_dx[ BUFFER_SIZE-MA4_SIZE]; // delta
extern uint32_t MAX_an_x[ BUFFER_SIZE]; //ir
extern uint32_t MAX_an_y[ BUFFER_SIZE]; //red

void maxim_heart_rate_and_oxygen_saturation(uint32_t *pun_ir_buffer ,  
                                            uint32_t n_ir_buffer_length, 
                                            uint32_t *pun_red_buffer ,   
                                            uint32_t *pn_spo2, uint8_t *pch_spo2_valid ,  
                                            uint32_t *pn_heart_rate , 
                                            uint8_t  *pch_hr_valid);
void maxim_find_peaks( uint32_t *pn_locs, uint32_t *pn_npks,  uint32_t *pn_x, uint32_t n_size, uint32_t n_min_height, uint32_t n_min_distance, uint32_t n_max_num );
void maxim_peaks_above_min_height( uint32_t *pn_locs, uint32_t *pn_npks,  uint32_t *pn_x, uint32_t n_size, uint32_t n_min_height );
void maxim_remove_close_peaks( uint32_t *pn_locs, uint32_t *pn_npks,   uint32_t  *pn_x, uint32_t n_min_distance );
void maxim_sort_ascend( uint32_t *pn_x, uint32_t n_size );
void maxim_sort_indices_descend(  uint32_t  *pn_x, uint32_t *pn_indx, uint32_t n_size);
void returndatetime(char *datetime) ;
#endif /* ALGORITHM_H_ */