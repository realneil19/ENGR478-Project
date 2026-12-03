#pragma once
#include <stdint.h>
#include <stdbool.h>

// ============================================================================
// Shared Audio Timing & Buffer Constants
// ============================================================================
// Match your measured ~24.67 kHz LRC sample rate (MCKDIV = 10 on 32 MHz PCLK2 -> 25 kHz)

#define AUDIO_SAMPLE_RATE_HZ       25000U
#define STEREO_FRAMES_PER_BLOCK    256U
#define DMA_WORDS_PER_BLOCK        (STEREO_FRAMES_PER_BLOCK * 2U)   // 512 words
#define HALF_BUFFER_FRAMES         (STEREO_FRAMES_PER_BLOCK / 2U)   // 128 frames
#define HALF_BUFFER_WORDS          (DMA_WORDS_PER_BLOCK / 2U)       // 256 words

// Fits safely inside enabled AXISRAM1/2 (32,768 words = 128 KB = ~0.65 sec)
#define AUDIO_MAX_TRACK_WORDS      32768U


// ============================================================================
// Shared System State & Track Buffer
// ============================================================================
typedef enum
{
    STATE_IDLE = 0,
    STATE_RECORDING,
    STATE_PLAYING,
    STATE_STREAMING_TX,   // Ready for Board 1 -> Ethernet TX
    STATE_STREAMING_RX    // Ready for Board 2 <- Ethernet RX
} AudioState;

extern volatile AudioState audio_state;
extern volatile uint32_t   track_total_samples;


// Defined once in a single .c file (e.g., main.c or Audio_Common.c)
extern int32_t recorded_track [AUDIO_MAX_TRACK_WORDS];
