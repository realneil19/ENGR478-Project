#include "stm32n657xx.h"
#include <math.h>
#include "Audio_Common.h"

// ===========================================================================

void Enable_FPU (void)
{
    SCB->CPACR |= (0xFU << 20U) | (0xFU << 22U);
    __DSB();
    __ISB();
}

// ===========================================================================
// Wave Forms for speaker testing

void Fill_Square_Block
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step)
{
    for (uint32_t n = 0U; n < stereo_frames; n++)
    {
        int32_t val = ((*phase_acc) < 0x80000000U) ? 0x20000000 : -0x20000000;
        dst[2U * n]      = val;
        dst[2U * n + 1U] = val;
        *phase_acc += phase_step;
    }

    SCB_CleanDCache_by_Addr (
		(uint32_t *) dst, 
		(int32_t) (stereo_frames * 2U * sizeof(int32_t)) );
		
    __DSB();
}

void Fill_Sine_Block (int32_t *dst, uint32_t stereo_frames)
{
    // 24-bit signed max is 8,388,607 (0x7FFFFF); use ~25% amplitude (2,000,000) for clean, safe volume
    const float amplitude = 750000000.0f;
    const float two_pi    = 6.28318530718f;

    for (uint32_t n = 0U; n < stereo_frames; n++)
    {
        float angle    = (two_pi * (float)n) / (float)stereo_frames;
        int32_t sample = (int32_t)(amplitude * sinf(angle));

        dst[2U * n]      = sample; // Left channel
        dst[2U * n + 1U] = sample; // Right channel
    }

    SCB_CleanDCache_by_Addr (
		(uint32_t *) dst, 
		(int32_t) (stereo_frames * 2U * sizeof(int32_t)) );
		
    __DSB();
}

void Fill_Sine_Sweep_Half (int32_t *dst_half, uint32_t stereo_frames)
{
    static float phase     = 0.0f;
    static float freq_hz   = 440.0f;
    static float freq_step = 1.5f; // Sweeps pitch smoothly every sample

    const float amplitude = 1600000000.0f;
    const float two_pi    = 6.28318530718f;

    for (uint32_t n = 0U; n < stereo_frames; n++)
    {
        int32_t sample = (int32_t)(amplitude * sinf(phase));
        dst_half[2U * n]      = sample; // Left
        dst_half[2U * n + 1U] = sample; // Right

        phase += (two_pi * freq_hz) / (float)AUDIO_SAMPLE_RATE_HZ;
        if (phase >= two_pi)
        {
            phase -= two_pi;
        }

        // Sweep between 440 Hz and 1320 Hz
        freq_hz += freq_step;
        if (freq_hz >= 1320.0f || freq_hz <= 440.0f)
        {
            freq_step = -freq_step;
        }
    }

    // Flush ONLY the updated half-buffer from Cortex-M55 D-Cache
    SCB_CleanDCache_by_Addr (
		(uint32_t *) dst_half, 
		(int32_t) (stereo_frames * 2U * sizeof(int32_t)) );
		
    __DSB();
}

void Fill_Buffer
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step)
{
	(void) phase_acc;
	(void) phase_step;

	uint32_t word_count = stereo_frames * 2U;

	for (uint32_t i = 0U; i < word_count; i++)
	{
		dst[i] = (i & 1U)
			   ? (int32_t)0x55555555U
			   : (int32_t)0xAAAAAAAAU;
	}

	SCB_CleanDCache_by_Addr (
		(uint32_t *) dst,
		(int32_t) (word_count * sizeof(uint32_t)));

	__DSB();
}

void Fill_Buffer2
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step)
{
	(void) phase_acc;
	(void) phase_step;

	uint32_t word_count = stereo_frames * 2U;

	for (uint32_t i = 0U; i < word_count; i++)
		dst[i] = (int32_t)0xAAAAAAAAU;

	SCB_CleanDCache_by_Addr (
		(uint32_t *) dst,
		(int32_t) (word_count * sizeof(uint32_t)) );

	__DSB();
}

// In AudioWaves.c:
void AudioWaves_FillSineFreq(int32_t *dst, uint32_t stereo_frames, float freq_hz)
{
    const float two_pi = 6.28318530718f;
    for (uint32_t n = 0U; n < stereo_frames; n++)
    {
        float angle    = (two_pi * freq_hz * (float)n) / (float)AUDIO_SAMPLE_RATE_HZ;
        int32_t sample = (int32_t)(1000000.0f * sinf(angle));
        dst[2U * n]      = sample;
        dst[2U * n + 1U] = sample;
    }
}
