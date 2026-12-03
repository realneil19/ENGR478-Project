#include "stm32n657xx.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "AudioWaves.h"
#include "HeartBeat.h"
#include "Speaker.h"

/*
Handoff facts:
- target system STM32N657X0H3Q
- previous code worked on a NUCLEO-L476RG
    config DMA
	config GPIO
	config SAI

- Speaker - Adafruit I2S 3W Class D Amplifier Breakout - MAX98357A
- PG01 .. SAI 2 SCK B .. clock
- PG02 .. SAI 2 FS B .. word select
- PA03 .. SAI 2 SD B .. data

- PG01 and PG02 produce signals via Run_DMA_Tone_Test
- PA03 produces a signal via Run_Direct_PA3_Test / Direct SAI1B FIFO test 
- PA03 produces a signal via Run_DMA_Tone_Test / a DMA test

*/

// ===========================================================================

__attribute__((aligned(32)))
int32_t speaker_dma_buf [DMA_WORDS_PER_BLOCK];

volatile uint8_t dma_half_ready = 0U; // 1 = first half done, 2 = second half done

// Hardware GPDMA Linked-List Node (must be 32-byte aligned in SRAM)
__attribute__((aligned(32)))
GPDMA_LL_Node_t speaker_ll_node;


volatile bool dma_block_done = false;
volatile uint32_t dma_irq_count = 0;

static bool bInited = false;

static void Start_Speaker_Circular_DMA (void);

// ===========================================================================

static void Speaker_SAI1_Clock_Init (void)
{
    RCC->CCIPR7 =
        (RCC->CCIPR7 & ~RCC_CCIPR7_SAI1SEL_Msk)
        | (0U << RCC_CCIPR7_SAI1SEL_Pos);   // PCLK2
//        | (2U << RCC_CCIPR7_SAI1SEL_Pos);   // SAI1 kernel clock = IC7
}

// ===========================================================================
// PA3 = SD
// PG1 = SCK
// PG2 = FS -> Alternate Function mode (10)

static void Speaker_GPIO_Init (void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN | RCC_AHB4ENR_GPIOGEN;
    (void)RCC->AHB4ENR;

    // Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
    GPIOA->MODER &= ~GPIO_MODER_MODE3_Msk;
    GPIOA->MODER |=  (2U << GPIO_MODER_MODE3_Pos);

    GPIOG->MODER &= ~(GPIO_MODER_MODE1_Msk | GPIO_MODER_MODE2_Msk);
    GPIOG->MODER |=  (2U << GPIO_MODER_MODE1_Pos) | (2U << GPIO_MODER_MODE2_Pos);

    // Configure Pin Speed
    GPIOA->OSPEEDR |= GPIO_OSPEEDR_OSPEED3_Msk;
    GPIOG->OSPEEDR |= GPIO_OSPEEDR_OSPEED1_Msk | GPIO_OSPEEDR_OSPEED2_Msk;

    // Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT3_Msk;
    GPIOG->OTYPER &= ~(GPIO_OTYPER_OT1_Msk | GPIO_OTYPER_OT2_Msk);

	// Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD3_Msk;
    GPIOG->PUPDR &= ~(GPIO_PUPDR_PUPD1_Msk | GPIO_PUPDR_PUPD2_Msk);

	// Alternate Function
    GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL3_Msk;
    GPIOA->AFR[0] |=  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL3_Pos);

    GPIOG->AFR[0] &= ~(GPIO_AFRL_AFSEL1_Msk | GPIO_AFRL_AFSEL2_Msk);
    GPIOG->AFR[0] |=  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL1_Pos)
                   |  (SAI1_B_GPIO_AF << GPIO_AFRL_AFSEL2_Pos);
}

// ===========================================================================

static void Speaker_SAI1B_Configure_Base (bool enable_dma)
{
	RCC->APB2ENR |= RCC_APB2ENR_SAI1EN;
    (void)RCC->APB2ENR;

    SAI1_Block_B->CR1 &= ~SAI_xCR1_SAIEN;
    while ((SAI1_Block_B->CR1 & SAI_xCR1_SAIEN) != 0U) {}

    SAI1_Block_B->CR1 =
          SAI_xCR1_DS_2
        | SAI_xCR1_DS_1
        | SAI_xCR1_DS_0
        | (10U << SAI_xCR1_MCKDIV_Pos);

    SAI1_Block_B->FRCR =
          (63U << SAI_xFRCR_FRL_Pos)
        | (31U << SAI_xFRCR_FSALL_Pos)
        | SAI_xFRCR_FSDEF
        | SAI_xFRCR_FSOFF;

    SAI1_Block_B->SLOTR =
          (3U << SAI_xSLOTR_SLOTEN_Pos)
        | (1U << SAI_xSLOTR_NBSLOT_Pos)
        | (2U << SAI_xSLOTR_SLOTSZ_Pos);

	SAI1_Block_B->CR2 = SAI_xCR2_FTH_2; // FIFO threshold

    SAI1_Block_B->CLRFR = 0xFFFFFFFFU;

    if (enable_dma)
        SAI1_Block_B->CR1 |= SAI_xCR1_DMAEN;
}

// ===========================================================================

void Speaker_Start_Hardware (void)
{
    dma_half_ready = 0U;
    Speaker_SAI1B_Configure_Base(true);
    SAI1_Block_B->CR1 &= ~SAI_xCR1_SAIEN;
    SAI1_Block_B->CLRFR = 0xFFFFFFFFU;
    __DSB();

    Start_Speaker_Circular_DMA();
    SAI1_Block_B->CR1 |= SAI_xCR1_SAIEN;
}

void Speaker_Stop_Hardware (void)
{
	// Suspend GPDMA1 Channel 1 cleanly before resetting
	// Only suspend GPDMA1 Channel 1 if it is currently active (EN == 1);
	    // setting SUSP on an already-idle channel never asserts SUSPF!
	if ((GPDMA1_Channel1->CCR & DMA_CCR_EN) != 0U)
	{
		GPDMA1_Channel1->CCR |= DMA_CCR_SUSP;
		while ((GPDMA1_Channel1->CSR & DMA_CSR_SUSPF) == 0U) {}
	}

	// Reset GPDMA1 Channel 1 (clears EN, CLLR, and internal FIFOs immediately)
	GPDMA1_Channel1->CCR |= DMA_CCR_RESET;
	while ((GPDMA1_Channel1->CCR & DMA_CCR_RESET) != 0U) {}
	GPDMA1_Channel1->CFCR = 0xFFFFFFFFU;

	// Now disable SAI1 Block B
	SAI1_Block_B->CR1 &= ~SAI_xCR1_SAIEN;
	while ((SAI1_Block_B->CR1 & SAI_xCR1_SAIEN) != 0U) {}
}

// ===========================================================================
// Test

static void Start_Speaker_DMA_Buffer (void)
{
    GPDMA1_Channel1->CCR &= ~DMA_CCR_EN;
    while ((GPDMA1_Channel1->CCR & DMA_CCR_EN) != 0U) {}

    GPDMA1_Channel1->CFCR = 0xFFFFFFFFU;
    GPDMA1_Channel1->CSAR = (uint32_t)speaker_dma_buf;
    GPDMA1_Channel1->CDAR = (uint32_t)&SAI1_Block_B->DR;
    GPDMA1_Channel1->CBR1 = DMA_WORDS_PER_BLOCK * sizeof(uint32_t);
    // GPDMA1_Channel1->CCR  = DMA_CCR_TCIE | DMA_CCR_EN;
    GPDMA1_Channel1->CCR  = DMA_CCR_EN;
}

static void Start_Speaker_Circular_DMA (void)
{
	/* Safely halt an active circular linked-list GPDMA channel before
	 * reconfiguring. Clearing DMA_CCR_EN directly while a linked-list
	 * burst is running can hang; suspending first (SUSP) and issuing
	 * RESET cleanly clears EN, CLLR, and FIFOs.
	*/
	if ((GPDMA1_Channel1->CCR & DMA_CCR_EN) != 0U)
	{
	    GPDMA1_Channel1->CCR |= DMA_CCR_SUSP;
	    while ((GPDMA1_Channel1->CSR & DMA_CSR_SUSPF) == 0U) {}
	    GPDMA1_Channel1->CCR |= DMA_CCR_RESET;
	    while ((GPDMA1_Channel1->CCR & DMA_CCR_RESET) != 0U) {}
	}

    GPDMA1_Channel1->CFCR = 0xFFFFFFFFU;

    // Only CBR1 and CSAR need to reload on each circular loop!
    // (Memory layout of a GPDMA node when only UB1 + USA + ULL are set:
    //  Word 0 = CBR1, Word 1 = CSAR, Word 2 = CLLR)
    speaker_ll_node.CTR1 = DMA_WORDS_PER_BLOCK * sizeof(uint32_t); // Word 0: CBR1
    speaker_ll_node.CTR2 = (uint32_t) speaker_dma_buf;            // Word 1: CSAR

    uint32_t node_addr = (uint32_t) &speaker_ll_node;
    speaker_ll_node.CBR1 = (node_addr & DMA_CLLR_LA_Msk)
                         | DMA_CLLR_UB1
                         | DMA_CLLR_USA
                         | DMA_CLLR_ULL;                         // Word 2: CLLR

    // Flush node from Cortex-M55 D-Cache
    SCB_CleanDCache_by_Addr ((uint32_t *)&speaker_ll_node, sizeof(speaker_ll_node));
    __DSB();

    // Configure static channel registers once
    GPDMA1_Channel1->CTR1 = DMA_CTR1_SINC
                          | DMA_CTR1_SDW_LOG2_1
                          | DMA_CTR1_DDW_LOG2_1
                          | DMA_CTR1_SSEC
                          | DMA_CTR1_DSEC;

    GPDMA1_Channel1->CTR2 = (GPDMA1_REQUEST_SAI1_B_TX << DMA_CTR2_REQSEL_Pos)
                          | DMA_CTR2_DREQ;

    GPDMA1_Channel1->CBR1 = DMA_WORDS_PER_BLOCK * sizeof(uint32_t);
    GPDMA1_Channel1->CSAR = (uint32_t) speaker_dma_buf;
    GPDMA1_Channel1->CDAR = (uint32_t) &SAI1_Block_B->DR;

    // Point GPDMA1_Channel1 to the 3-word circular reload node
    GPDMA1_Channel1->CLBAR = (node_addr & DMA_CLBAR_LBA_Msk);
    GPDMA1_Channel1->CLLR  = speaker_ll_node.CBR1;

    __DSB();
    // GPDMA1_Channel1->CCR = DMA_CCR_EN;
	GPDMA1_Channel1->CCR = DMA_CCR_HTIE | DMA_CCR_TCIE | DMA_CCR_EN;
}

// ===========================================================================
// Test speaker configuration with a test tone

void Reload_Speaker_DMA (void)
{
    GPDMA1_Channel1->CCR &= ~DMA_CCR_EN;

    while (GPDMA1_Channel1->CCR & DMA_CCR_EN)
    { }

    GPDMA1_Channel1->CFCR = DMA_CFCR_TCF;
    __DSB();

    GPDMA1_Channel1->CSAR = (uint32_t)speaker_dma_buf;
    GPDMA1_Channel1->CDAR = (uint32_t)&SAI1_Block_B->DR;
    GPDMA1_Channel1->CBR1 =
        DMA_WORDS_PER_BLOCK * sizeof(uint32_t);

    __DSB();

    GPDMA1_Channel1->CCR = DMA_CCR_EN;
}

// ===========================================================================

void GPDMA1_CH1_IRQHandler (void)
{
	dma_irq_count++;
	uint32_t csr = GPDMA1_Channel1->CSR;

	if ((csr & DMA_CSR_HTF) != 0U)
	{
		GPDMA1_Channel1->CFCR = DMA_CFCR_HTF;
		dma_half_ready = 1U;
	}

	if ((csr & DMA_CSR_TCF) != 0U)
	{
		GPDMA1_Channel1->CFCR = DMA_CFCR_TCF;
		dma_half_ready = 2U;
	}

	if ((csr & (DMA_CSR_USEF | DMA_CSR_ULEF | DMA_CSR_DTEF)) != 0U)
	{
		GPDMA1_Channel1->CFCR = DMA_CFCR_USEF | DMA_CFCR_ULEF | DMA_CFCR_DTEF;
	}
}

// ==============================================================================

static volatile uint32_t playback_word_idx = 0U;
static volatile bool playback_finished     = false;
static volatile uint8_t drain_half_buffers = 0U;

static void Fill_Playback_From_Track (
		int32_t *dst_half,
		uint32_t stereo_frames,
		const int32_t *track,
		uint32_t total_words)
{
    for (uint32_t n = 0U; n < stereo_frames; n++)
    {
        int32_t out_sample = 0;

        if ((playback_word_idx + 1U) < total_words)
        {
            // Sum Left + Right slots so whichever slot the INMP441 uses is captured
            int32_t left  = track[playback_word_idx];
            int32_t right = track[playback_word_idx + 1U];
            playback_word_idx += 2U;

            // Sign-extend 24-bit values and boost up to 32-bit speaker range with clamping
            left  = (left << 8) >> 8;
            right = (right << 8) >> 8;

            int64_t boosted = ((int64_t)left + (int64_t)right) << 10;
            if (boosted >  2000000000LL) boosted =  2000000000LL;
            if (boosted < -2000000000LL) boosted = -2000000000LL;
            out_sample = (int32_t)boosted;
        }
        else
        {
            playback_finished = true;
        }

        dst_half[2U * n]      = out_sample;
        dst_half[2U * n + 1U] = out_sample;
    }

    SCB_CleanDCache_by_Addr(
		(uint32_t *) dst_half, 
		(int32_t)(stereo_frames * 2U * sizeof(int32_t)) );
		
    __DSB();
}

// ==============================================================================

void Speaker_Init (void)
{
    if (bInited)
    	return;

	Enable_FPU();
    
    RCC->AHB1ENR |= RCC_AHB1ENR_GPDMA1EN;
    RCC->APB2ENR |= RCC_APB2ENR_SAI1EN;
    (void)RCC->AHB1ENR;

    Speaker_SAI1_Clock_Init();
    Speaker_GPIO_Init();

    GPDMA1->SECCFGR  |= DMA_SECCFGR_SEC1;
    GPDMA1->PRIVCFGR |= DMA_PRIVCFGR_PRIV1;

    NVIC_ClearPendingIRQ (GPDMA1_Channel1_IRQn);
    NVIC_SetPriority (GPDMA1_Channel1_IRQn, 5U);
    NVIC_EnableIRQ (GPDMA1_Channel1_IRQn);

    bInited = true;
}

// ==============================================================================

void Speaker_StartTrack (const int32_t *track, uint32_t total_words)
{
    playback_word_idx = 0U;
    playback_finished = false;
    drain_half_buffers = 0U;

    Fill_Playback_From_Track (speaker_dma_buf, HALF_BUFFER_FRAMES, track, total_words);
    Fill_Playback_From_Track (&speaker_dma_buf[HALF_BUFFER_WORDS], HALF_BUFFER_FRAMES, track, total_words);

    Speaker_Start_Hardware ();
}

// ==============================================================================

bool Speaker_ServiceTrack (const int32_t *track, uint32_t total_words)
{
    if (dma_half_ready == 1U)
    {
        dma_half_ready = 0U;
        if (!playback_finished)
        {
            Fill_Playback_From_Track (speaker_dma_buf, HALF_BUFFER_FRAMES, track, total_words);
        }
        else
        {
            drain_half_buffers++;
        }
    }
    else if (dma_half_ready == 2U)
    {
        dma_half_ready = 0U;
        if (!playback_finished)
        {
            Fill_Playback_From_Track (&speaker_dma_buf[HALF_BUFFER_WORDS], HALF_BUFFER_FRAMES, track, total_words);
        }
        else
        {
            drain_half_buffers++;
        }
    }

    if (playback_finished && (drain_half_buffers >= 2U))
	{
	   Speaker_Stop_Hardware ();
	   return true; // Playback done
	}

    return false; // Still playing
}

// ==============================================================================

static volatile uint32_t live_rx_write = 0U;
static volatile uint32_t live_rx_read  = 0U;
static volatile uint8_t  live_empty_halves = 0U;

void Speaker_LivePushWords (const int32_t *words, uint32_t count)
{
    for (uint32_t i = 0U; i < count; i++)
    {
        recorded_track [live_rx_write & (AUDIO_MAX_TRACK_WORDS - 1U)] = words[i];
        live_rx_write++;
    }
}

void Speaker_StartLiveStream (void)
{
    live_empty_halves = 0U;

    /* Pre-fill both halves of speaker_dma_buf with silence (or initial packet) */
    for (uint32_t i = 0U; i < DMA_WORDS_PER_BLOCK; i++)
        speaker_dma_buf[i] = 0;

    SCB_CleanDCache_by_Addr((uint32_t *)speaker_dma_buf, sizeof(speaker_dma_buf));
    __DSB();

	Speaker_Start_Hardware ();
}

bool Speaker_ServiceLiveStream (void)
{
    int32_t *dst_half = NULL;
    if (dma_half_ready == 1U)
    {
        dma_half_ready = 0U;
        dst_half = &speaker_dma_buf[0];
    }
    else if (dma_half_ready == 2U)
    {
        dma_half_ready = 0U;
        dst_half = &speaker_dma_buf[HALF_BUFFER_WORDS];
    }

    if (dst_half != NULL)
    {
        uint32_t avail = live_rx_write - live_rx_read;
        if (avail >= HALF_BUFFER_WORDS)
        {
            live_empty_halves = 0U;
            for (uint32_t n = 0U; n < HALF_BUFFER_FRAMES; n++)
            {
                int32_t left  = recorded_track[live_rx_read & (AUDIO_MAX_TRACK_WORDS - 1U)];
                live_rx_read++;
                int32_t right = recorded_track[live_rx_read & (AUDIO_MAX_TRACK_WORDS - 1U)];
                live_rx_read++;

                left  = (left << 8) >> 8;
                right = (right << 8) >> 8;

                int64_t boosted = ((int64_t)left + (int64_t)right) << 10;
                if (boosted >  2000000000LL) boosted =  2000000000LL;
                if (boosted < -2000000000LL) boosted = -2000000000LL;

                dst_half[2U * n]      = (int32_t)boosted;
                dst_half[2U * n + 1U] = (int32_t)boosted;
            }
        }
        else
        {
            /* Output silence if jitter buffer momentarily empties */
            for (uint32_t i = 0U; i < HALF_BUFFER_WORDS; i++)
                dst_half[i] = 0;

            live_empty_halves++;
        }

        SCB_CleanDCache_by_Addr((uint32_t *)dst_half, (int32_t)(HALF_BUFFER_WORDS * sizeof(int32_t)));
        __DSB();
    }

    /* Stop speaker cleanly after ~8 consecutive empty half-buffers (~40 ms of silence after button release) */
    if (live_empty_halves >= 8U)
    {
        Speaker_Stop_Hardware ();

        live_rx_write = 0U;
        live_rx_read  = 0U;
        return true;
    }

    return false;
}

uint32_t Speaker_LiveAvailWords (void)
{
    return live_rx_write - live_rx_read;
}

// =====================================================================

static bool     ring_active      = false;
static bool     ring_tone_on     = false;
static uint32_t ring_cycle_start = 0U;
static uint32_t ring_phase       = 0U;

void Speaker_Start_Ring(void)
{
    ring_active      = true;
    ring_tone_on     = false;
    ring_cycle_start = 0U;
    ring_phase       = 0U;

    for (uint32_t i = 0U; i < DMA_WORDS_PER_BLOCK; i++)
        speaker_dma_buf[i] = 0;

    SCB_CleanDCache_by_Addr ((uint32_t *)speaker_dma_buf, sizeof(speaker_dma_buf));
    __DSB();

	Speaker_Start_Hardware ();
}

void Speaker_Service_Ring (uint32_t now_ms)
{
    if (!ring_active) return;

    if (ring_cycle_start == 0U)
        ring_cycle_start = now_ms;

    uint32_t elapsed = (now_ms - ring_cycle_start) % 2000U; // 2.0 sec ring cadence
    ring_tone_on = (elapsed < 400U);                        // 400 ms chime, 1600 ms pause

    int32_t *dst_half = NULL;
    if (dma_half_ready == 1U)
    {
        dma_half_ready = 0U;
        dst_half = &speaker_dma_buf [0];
    }
    else if (dma_half_ready == 2U)
    {
        dma_half_ready = 0U;
        dst_half = &speaker_dma_buf[HALF_BUFFER_WORDS];
    }

    if (dst_half != NULL)
    {
        for (uint32_t n = 0U; n < HALF_BUFFER_FRAMES; n++)
        {
            int32_t sample = 0;
            if (ring_tone_on)
            {
                // Clean ~446 Hz square-triangle chime at ~25 kHz sample rate (period = 56 frames)
                uint32_t pos = ring_phase % 56U;
                sample = (pos < 28U) ? 180000000 : -180000000;
                ring_phase++;
            }
            dst_half[2U * n]      = sample;
            dst_half[2U * n + 1U] = sample;
        }
        SCB_CleanDCache_by_Addr ((uint32_t *)dst_half, (int32_t)(HALF_BUFFER_WORDS * sizeof(int32_t)));
        __DSB();
    }
}

void Speaker_Stop_Ring (void)
{
    if (!ring_active) return;
    ring_active = false;

    Speaker_Stop_Hardware ();
}

