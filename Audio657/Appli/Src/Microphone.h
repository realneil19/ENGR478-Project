#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "Audio_Common.h"

// ================================================================================
// Define Global Audio Variables


#define GPDMA1_REQUEST_SAI1_B  92U
#define GPDMA1_REQUEST_SAI2_B  94U

// Global state and tracking variables
extern volatile bool speaker_tone_active;
extern volatile bool mic_live_block_ready;

// Audio buffers
extern int32_t dma_mic_buffer [STEREO_FRAMES_PER_BLOCK];       // Active DMA buffer
extern int32_t recorded_track [AUDIO_MAX_TRACK_WORDS]; // Long-term storage buffer
__attribute__ ((aligned(32)))
extern int32_t dma_speaker_buffer [STEREO_FRAMES_PER_BLOCK]; // Fed by DMA1 Channel 2 (Speaker TX)
extern volatile uint32_t playback_index;

// ================================================================================

void config_Mic (void);
void config_DMA_Mic (void);
bool Audio_Clock_Init (void);
void config_SAI_Mic (void);
void Microphone_Init (void);
void GPDMA1_CH0_IRQHandler (void);
