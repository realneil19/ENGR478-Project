#include "stm32n657xx.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "AudioWaves.h"
#include "Button.h"
#include "LEDs.h"
#include "HeartBeat.h"
#include "Speaker.h"
#include "Speaker_Tests.h"
#include "Ethernet.h"

// ===========================================================================

static void Run_Direct_PA3_Test (void);
static void Run_DMA_Tone_Test (void);


// ===========================================================================
// Speaker Tests

void get_Speaker_Diags (void)
{
    // RCC / clock diagnostics
    volatile uint32_t rcc_cr = RCC->CR;
    volatile uint32_t rcc_ahb1enr = RCC->AHB1ENR;
    volatile uint32_t rcc_apb2enr = RCC->APB2ENR;
    volatile uint32_t rcc_ccipr7 = RCC->CCIPR7;
    volatile uint32_t check_gpdma1_clock = RCC->AHB1ENR & RCC_AHB1ENR_GPDMA1EN;
    volatile uint32_t check_sai1_bus = RCC->APB2ENR & RCC_APB2ENR_SAI1EN;
    volatile uint32_t check_sai1_kernel_clock = RCC->CCIPR7 & RCC_CCIPR7_SAI1SEL_Msk;


    /*
     * Speaker GPIO:
     *
     * PA3 = SAI1_SD_B
     * PG1 = SAI1_SCK_B
     * PG2 = SAI1_FS_B
     *
     * PA3 uses AFR[0].
     * PG1 and PG2 also use AFR[0].
     */
    volatile uint32_t gpioa_mode = GPIOA->MODER;
    volatile uint32_t gpioa_afrl = GPIOA->AFR[0];
    volatile uint32_t gpioa_speed = GPIOA->OSPEEDR;
    volatile uint32_t gpioa_type = GPIOA->OTYPER;
    volatile uint32_t gpioa_pull = GPIOA->PUPDR;
    volatile uint32_t gpiog_mode = GPIOG->MODER;
    volatile uint32_t gpiog_afrl = GPIOG->AFR[0];
    volatile uint32_t gpiog_speed = GPIOG->OSPEEDR;
    volatile uint32_t gpiog_type = GPIOG->OTYPER;
    volatile uint32_t gpiog_pull = GPIOG->PUPDR;


    // SAI1 Block B diagnostics.
    volatile uint32_t sai1_cr1 = SAI1_Block_B->CR1;
    volatile uint32_t sai1_cr2 = SAI1_Block_B->CR2;
    volatile uint32_t sai1_frcr = SAI1_Block_B->FRCR;
    volatile uint32_t sai1_slot = SAI1_Block_B->SLOTR;
    volatile uint32_t sai1_sr = SAI1_Block_B->SR;
    volatile uint32_t sai1_im = SAI1_Block_B->IMR;
    volatile uint32_t sai_enabled = SAI1_Block_B->CR1 & SAI_xCR1_SAIEN;
    volatile uint32_t sai_dma_enabled = SAI1_Block_B->CR1 & SAI_xCR1_DMAEN;
    volatile uint32_t sai_fifo_request = SAI1_Block_B->SR & SAI_xSR_FREQ;

    /*
     * GPDMA1 Channel 1 diagnostics.
     *
     * Speaker transfer:
     *   dma_speaker_buffer -> SAI1 Block B DR
     */
    volatile uint32_t gpdma1_ch1_ccr = GPDMA1_Channel1->CCR;
    volatile uint32_t gpdma1_ch1_ctr1 = GPDMA1_Channel1->CTR1;
    volatile uint32_t gpdma1_ch1_ctr2 = GPDMA1_Channel1->CTR2;
    volatile uint32_t gpdma1_ch1_csar = GPDMA1_Channel1->CSAR;
    volatile uint32_t gpdma1_ch1_cdar = GPDMA1_Channel1->CDAR;
    volatile uint32_t gpdma1_ch1_cbr1 = GPDMA1_Channel1->CBR1;
    volatile uint32_t gpdma1_ch1_csr = GPDMA1_Channel1->CSR;


    // Application diagnostics.
    volatile uint32_t speaker_buffer_address = (uint32_t)speaker_dma_buf;

    // NVIC settings
    volatile uint32_t primask = __get_PRIMASK();

    volatile uint32_t nvic_enabled =
        NVIC->ISER[GPDMA1_Channel1_IRQn >> 5];

    volatile uint32_t dcache_enabled = SCB->CCR & SCB_CCR_DC_Msk;

    // DMA Buffer
    volatile uint32_t speaker_buf0 = speaker_dma_buf[0];
    volatile uint32_t speaker_buf1 = speaker_dma_buf[1];
    volatile uint32_t speaker_buf2 = speaker_dma_buf[2];
    volatile uint32_t speaker_buf3 = speaker_dma_buf[3];

    volatile uint32_t dma_tcf  = GPDMA1_Channel1->CSR & DMA_CSR_TCF;
    volatile uint32_t dma_htf  = GPDMA1_Channel1->CSR & DMA_CSR_HTF;
    volatile uint32_t dma_dtef = GPDMA1_Channel1->CSR & DMA_CSR_DTEF;
    volatile uint32_t dma_ulef = GPDMA1_Channel1->CSR & DMA_CSR_ULEF;
    volatile uint32_t dma_usef = GPDMA1_Channel1->CSR & DMA_CSR_USEF;
    volatile uint32_t dma_idle = GPDMA1_Channel1->CSR & DMA_CSR_IDLEF;


    int a = 1;
}

// ===========================================================================
// TEST: Direct FIFO writes without DMA to isolate PA3 pin/AF/SAI data path

static void Run_Direct_PA3_Test (void)
{
	Speaker_Init ();
	Speaker_Start_Hardware();

    uint32_t sample = 0x40000000U;
    uint32_t toggle_counter = 0U;

    while (1)
    {
        if ((SAI1_Block_B->SR & SAI_xSR_FREQ) != 0U)
        {
            SAI1_Block_B->DR = sample;
            toggle_counter++;
            if ((toggle_counter % 32U) == 0U)
            {
                sample = (sample == 0x40000000U) ? (uint32_t)(-0x40000000) : 0x40000000U;
            }
        }
    }
}

// ===========================================================================
// Test speaker configuration with a test tone

static void Run_DMA_Tone_Test (void)
{
	Speaker_Init ();
	__enable_irq();

    // Pre-compute one full cycle of the 24-bit sine wave
    Fill_Sine_Block (speaker_dma_buf, SAMPLES_PER_CYCLE);
    SCB_CleanDCache_by_Addr ((uint32_t *)&speaker_dma_buf, sizeof(speaker_dma_buf));
    __DSB();

    Speaker_Start_Hardware ();

    while (1)
    {
    	if (dma_half_ready == 1U)
        {
            dma_half_ready = 0U;
            Fill_Sine_Sweep_Half(&speaker_dma_buf[0], HALF_BUFFER_FRAMES);
            SCB_CleanDCache_by_Addr((uint32_t *)&speaker_dma_buf[0], HALF_BUFFER_WORDS * sizeof(int32_t));
            __DSB();
        }
        else if (dma_half_ready == 2U)
        {
            dma_half_ready = 0U;
            Fill_Sine_Sweep_Half(&speaker_dma_buf[HALF_BUFFER_WORDS], HALF_BUFFER_FRAMES);
            SCB_CleanDCache_by_Addr((uint32_t *)&speaker_dma_buf[HALF_BUFFER_WORDS], HALF_BUFFER_WORDS * sizeof(int32_t));
            __DSB();
        }
    }
}

// ===========================================================================

void Speaker_Test (void)
{
    // Run_Direct_PA3_Test ();
    Run_DMA_Tone_Test ();

    // Start with Run_Direct_PA3_Test() to verify PA3 toggles with SAI1_Block_B->DR.
    // Once PA3 shows activity, switch to Run_DMA_Tone_Test().

    __WFI ();
}

void Speaker_Test2 (void)
{
	Speaker_Init ();
	__enable_irq();

	// static puts the 128 KB buffer in AXI SRAM (.bss), NOT on the call stack!

	// Fill 1 second of 24-bit stereo sine wave into recorded_track (25,000 frames = 50,000 words)
    const uint32_t test_frames = 16000U;
    const uint32_t test_words  = test_frames * 2U;

    AudioWaves_FillSineFreq(recorded_track, test_frames, 880.0f);

    Speaker_StartTrack (recorded_track, test_words);

    // Streams the 1-second test tone through the exact track playback path
    while (!Speaker_ServiceTrack (recorded_track, test_words))
    { }
}

