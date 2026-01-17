#ifndef RECORDER_STATE_H
#define RECORDER_STATE_H

/**
 * Recorder application state definitions
 */

// Define various states for the recorder
#define RECORDER_STATE_IDLE    0  // Idle - not recording or playing
#define RECORDER_STATE_READY   1
#define RECORDER_STATE_RECORD  2  // Recording in progress
#define RECORDER_STATE_END     3  // Playback in progress
#define RECORDER_STATE_ERROR   4  // Error state  

// Global state variable - defined in main.c
extern uint8_t RECORDER_STATE;

#endif /* RECORDER_STATE_H */ 