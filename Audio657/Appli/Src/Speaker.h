#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "Audio_Common.h"

// ===========================================================================

// Adjust these if the STM32N657 datasheet/RM specifies different values
#ifndef GPDMA1_REQUEST_SAI1_B_TX
#define GPDMA1_REQUEST_SAI1_B_TX   92U
#endif

#ifndef SAI1_B_GPIO_AF
#define SAI1_B_GPIO_AF             6U
#endif

// Match your measured ~24.67 kHz LRC sample rate (MCKDIV = 10 on 32 MHz PCLK2 -> 25 kHz)
#define TONE_FREQ_HZ               880.0f   // A4 musical tone (or 750.0f)


// Make buffer hold an exact integer number of sine wave cycles so circular looping has zero click!
#define SAMPLES_PER_CYCLE          (AUDIO_SAMPLE_RATE_HZ / (uint32_t)TONE_FREQ_HZ) // 56 frames
#define DMA_WORDS_PER_BLOCK        (STEREO_FRAMES_PER_BLOCK * 2U)
#define HALF_BUFFER_FRAMES         (STEREO_FRAMES_PER_BLOCK / 2U)
#define HALF_BUFFER_WORDS          (DMA_WORDS_PER_BLOCK / 2U)

typedef struct {
    uint32_t CTR1;
    uint32_t CTR2;
    uint32_t CBR1;
    uint32_t CSAR;
    uint32_t CDAR;
    uint32_t CLLR;
} GPDMA_LL_Node_t;

__attribute__((aligned(32)))
extern int32_t speaker_dma_buf [DMA_WORDS_PER_BLOCK];

extern volatile uint8_t dma_half_ready;
// 1 = first half done, 2 = second half done

// Hardware GPDMA Linked-List Node (must be 32-byte aligned in SRAM)

__attribute__((aligned(32)))
extern GPDMA_LL_Node_t speaker_ll_node;

extern volatile bool dma_block_done;
extern volatile uint32_t dma_irq_count;

// ===============================================================================

void Speaker_Init (void);
void Speaker_StartTrack (const int32_t *track, uint32_t total_words);
bool Speaker_ServiceTrack (const int32_t *track, uint32_t total_words);

// ===============================================================================

void Speaker_LivePushWords (const int32_t *words, uint32_t count);
void Speaker_StartLiveStream (void);
bool Speaker_ServiceLiveStream (void);
uint32_t Speaker_LiveAvailWords (void);

// ===============================================================================

void Speaker_Start_Ring (void);
void Speaker_Service_Ring (uint32_t now_ms);
void Speaker_Stop_Ring (void);

void Speaker_Start_Hardware(void);
void Speaker_Stop_Hardware (void);
