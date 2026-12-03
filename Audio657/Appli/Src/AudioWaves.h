#pragma once

void Enable_FPU (void);

void Fill_Square_Block 
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step);
void Fill_Sine_Block 
	(int32_t *dst, uint32_t stereo_frames);
void Fill_Sine_Sweep_Half 
	(int32_t *dst_half, uint32_t stereo_frames);
void Fill_Buffer 
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step);
void Fill_Buffer2 
	(int32_t *dst, uint32_t stereo_frames, uint32_t *phase_acc, uint32_t phase_step);

// In AudioWaves.h (include <stdint.h> and <math.h> inside AudioWaves.c):
void AudioWaves_FillSineFreq(int32_t *dst, uint32_t stereo_frames, float freq_hz);
