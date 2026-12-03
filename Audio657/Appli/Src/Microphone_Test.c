#include <stdint.h>
#include "stm32n657xx.h"  // Direct CMSIS Register Definitions
#include <stdbool.h>
#include "Audio_Common.h"
#include "Button.h"
#include "LEDs.h"
#include "Speaker.h"
#include "Microphone.h"
#include "Microphone_Test.h"

// ================================================================================

void get_Microphone_Diags (void)
{
    /*
     * RCC / clock diagnostics
     *
     * The exact PLL registers depend on the N657 clock configuration.
     * These registers are safe diagnostics for the peripheral path.
     */
    volatile uint32_t rcc_cr = RCC->CR;
    volatile uint32_t rcc_ahb1enr = RCC->AHB1ENR;
    volatile uint32_t rcc_apb2enr = RCC->APB2ENR;
    volatile uint32_t rcc_cfgr1  = RCC->CFGR1;
	volatile uint32_t rcc_cfgr2  = RCC->CFGR2;
    volatile uint32_t rcc_ccipr7 = RCC->CCIPR7;
    volatile uint32_t rcc_hsicfgr = RCC->HSICFGR;

    volatile uint32_t check_gpdma1_clock = RCC->AHB1ENR & RCC_AHB1ENR_GPDMA1EN;
    volatile uint32_t check_sai2_bus = RCC->APB2ENR & RCC_APB2ENR_SAI2EN;
    volatile uint32_t check_sai2_kernel_clock = RCC->CCIPR7 & RCC_CCIPR7_SAI2SEL_Msk;
	volatile uint32_t ppre2 = (RCC->CFGR2 & RCC_CFGR2_PPRE2_Msk) >> RCC_CFGR2_PPRE2_Pos;
	volatile uint32_t hsidiv =
	    (RCC->HSICFGR & RCC_HSICFGR_HSIDIV_Msk) >>
	    RCC_HSICFGR_HSIDIV_Pos;

    /*
     * Microphone GPIO:
     *
     * PE11 = SAI2_SD_B
     * PE12 = SAI2_SCK_B
     * PE13 = SAI2_FS_B
     */
    volatile uint32_t gpioe_mode = GPIOE->MODER;
    volatile uint32_t gpioe_afrh = GPIOE->AFR[1];
    volatile uint32_t gpioe_speed = GPIOE->OSPEEDR;
    volatile uint32_t gpioe_type = GPIOE->OTYPER;
    volatile uint32_t gpioe_pull = GPIOE->PUPDR;

    // SAI2 Block B diagnostics.
    volatile uint32_t sai2_cr1 = SAI2_Block_B->CR1;
    volatile uint32_t sai2_cr2 = SAI2_Block_B->CR2;
    volatile uint32_t sai2_frcr = SAI2_Block_B->FRCR;
    volatile uint32_t sai2_slot = SAI2_Block_B->SLOTR;
    volatile uint32_t sai2_sr = SAI2_Block_B->SR;
    volatile uint32_t sai2_im = SAI2_Block_B->IMR;
	volatile uint32_t sai2_sel =
			(RCC->CCIPR7 & RCC_CCIPR7_SAI2SEL_Msk) >>
			RCC_CCIPR7_SAI2SEL_Pos;

    /*
     * GPDMA1 Channel 0 diagnostics.
     *
     * Microphone transfer:
     *   SAI2 Block B DR -> dma_mic_buffer
     */
    volatile uint32_t gpdma0_ccr = GPDMA1_Channel0->CCR;
    volatile uint32_t gpdma0_ctr1 = GPDMA1_Channel0->CTR1;
    volatile uint32_t gpdma0_ctr2 = GPDMA1_Channel0->CTR2;
    volatile uint32_t gpdma0_csar = GPDMA1_Channel0->CSAR;
    volatile uint32_t gpdma0_cdar = GPDMA1_Channel0->CDAR;
    volatile uint32_t gpdma0_cbr1 = GPDMA1_Channel0->CBR1;
    volatile uint32_t gpdma0_csr = GPDMA1_Channel0->CSR;

    // Application diagnostics.
    volatile uint32_t microphone_buffer_address = (uint32_t)dma_mic_buffer;
    volatile uint32_t recorded_track_address = (uint32_t)recorded_track;
    volatile uint32_t trackSamples = track_total_samples;

    int a = 1;
}

// ================================================================================

void test_SAI2_Mic_Clock (void)
{
    // Disable SAI
    SAI2_Block_B->CR1 &= ~SAI_xCR1_SAIEN;

    // Disable SAI DMA request
    SAI2_Block_B->CR1 &= ~SAI_xCR1_DMAEN;

    // Enable SAI
    SAI2_Block_B->CR1 |= SAI_xCR1_SAIEN;

    volatile uint32_t debug_sai_enabled = SAI1_Block_A->CR1 & SAI_xCR1_SAIEN;
    volatile uint32_t debug_sai_clock = RCC->APB2ENR & RCC_APB2ENR_SAI1EN;
}

// ================================================================================

void Microphone_Test (void)
{
	static int32_t playback_buf [AUDIO_MAX_TRACK_WORDS];

	LEDs_Init ();
    Button_Init ();
    Speaker_Init ();
	Microphone_Init ();
	__enable_irq ();

	// Test_SAI1B_Data ();
	get_Microphone_Diags ();

	int a = 1;
	while (true)
	{
		get_Microphone_Diags ();

		// Wait for Blue Button (PC13) press to start recording
		while (!get_Button_state ()) {}

		Green_On ();
		Red_Off ();
		uint32_t rec_words = 0U;
		mic_live_block_ready = false;
		audio_state        = STATE_STREAMING_TX;

		// Record 256-word blocks into recorded_track while button is held
		while (get_Button_state() && (rec_words + 256U <= AUDIO_MAX_TRACK_WORDS))
		{
			if (mic_live_block_ready)
			{
				mic_live_block_ready = false;
				/* Copy latest 256 words from mic buffer into sequential track */
				for (uint32_t i = 0U; i < 256U; i++)
				{
					playback_buf [rec_words + i] = recorded_track[i];
				}
				rec_words += 256U;
			}
		}

		audio_state = STATE_IDLE;
		Green_Off();

		// Play back the recorded clip once button is released
		if (rec_words > 0U)
		{
			Red_On();
			Speaker_StartTrack (playback_buf, rec_words);
			while (!Speaker_ServiceTrack (playback_buf, rec_words)) {}
			Red_Off();
		}
	}
}

