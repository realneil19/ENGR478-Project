#include <stdint.h>
#include "stm32n657xx.h"  // Direct CMSIS Register Definitions
#include <stdbool.h>
#include "Audio_Common.h"
#include "Microphone.h"

// Handoff facts:
// target system STM32N657X0H3Q

volatile bool speaker_tone_active = false;
volatile AudioState audio_state = STATE_IDLE;
volatile uint32_t track_total_samples = 0U;
volatile bool mic_live_block_ready = false;

__attribute__((aligned(32))) int32_t dma_mic_buffer [STEREO_FRAMES_PER_BLOCK];
__attribute__((aligned(32))) int32_t recorded_track [AUDIO_MAX_TRACK_WORDS];
__attribute__((aligned(32))) int32_t dma_speaker_buffer [STEREO_FRAMES_PER_BLOCK];
volatile uint32_t playback_index = 0U;

static bool bInited = false;

// ================================================================================
// Microphone - INMP441 Pre-Soldered I2S Omnidirectional Microphone Module
// PE12 .. SAI 1 SCK A .. clock
// PE13 .. SAI 1 FS A .. word select
// PE11 .. SAI 1 SD A .. data
//

/*
AD2 connection -> STM32 connection
GND -> GND

DIO 0 -> PE12 (Mic SCK)
DIO 1 -> PE13 (Mic FS)
DIO 2 -> PE11 (Mic SD)

DIO 3 -> PG01 (Speaker SCK)
DIO 4 -> PG02 (Speaker FS)
DIO 5 -> PA03 (Speaker SD)

DIO 6 -> PC13 Btn 1
 */


// ================================================================================
/*
	The original function was configuring an entire STM32L4 PLL 
	specifically for the SAI clock. On the STM32N657, the clock tree 
	is organized differently, and the system clock/PLL configuration 
	is normally handled earlier during startup.

	This smaller function only:
	1. Selects PCLK2 as the SAI1/SAI2 kernel clock.
	2. Enables the SAI1 and SAI2 peripheral clocks.
	3. Confirms the register writes completed.
	
	That is enough for the initial peripheral refactor. The remaining 
	question is whether the existing PCLK2 frequency and SAI MCKDIV 
	values produce the desired 48-kHz audio rate.
 */
 
bool Audio_Clock_Init(void)
{
    /*
     * Select PCLK2 as the kernel clock for both SAI peripherals.
     *
     * SAI1SEL = 000: PCLK2
     * SAI2SEL = 000: PCLK2
     */
    RCC->CCIPR7 &= ~(
          RCC_CCIPR7_SAI1SEL_Msk
        | RCC_CCIPR7_SAI2SEL_Msk
    );

    /*
     * Enable the SAI peripheral bus clocks.
     */
    RCC->APB2ENR |=
          RCC_APB2ENR_SAI1EN
        | RCC_APB2ENR_SAI2EN;

    // Force the register writes to complete.
    (void) RCC->APB2ENR;


    return true;
}

// ================================================================================
// Configure the DMA handler for the Microphone
// SAI2 Block B reciever
// GPDMA1 Channel 0

void config_DMA_Mic (void)
{
    // 1. Enable GPDMA1 clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPDMA1EN;
    (void)RCC->AHB1ENR;

	// Grant Secure + Privileged access to GPDMA1 Channel 0
    GPDMA1->SECCFGR  |= DMA_SECCFGR_SEC0;
    GPDMA1->PRIVCFGR |= DMA_PRIVCFGR_PRIV0;

    GPDMA1_Channel0->CCR &= ~DMA_CCR_EN;
    while ((GPDMA1_Channel0->CCR & DMA_CCR_EN) != 0U) {}

    /*
     * 2. Select the SAI2 Block B DMA request.
     *
     * GPDMA uses CTR2.REQSEL.
     * There is no GPDMA1_CSELR register on STM32N657.
     */
    GPDMA1_Channel0->CTR2 =
        (GPDMA1_REQUEST_SAI2_B << DMA_CTR2_REQSEL_Pos);

    /*
     * 3. Configure transfer widths and addressing.
     *
     * SAI data register: 32-bit
     * Microphone buffer: 32-bit
     * Peripheral address: fixed
     * Memory address: incremented
     */
    GPDMA1_Channel0->CTR1 =
          DMA_CTR1_DINC
        | DMA_CTR1_SDW_LOG2_1
        | DMA_CTR1_DDW_LOG2_1
        | DMA_CTR1_SSEC
	    | DMA_CTR1_DSEC;

    // 4. Configure source and destination addresses.
    GPDMA1_Channel0->CSAR = (uint32_t)&SAI2_Block_B->DR;
    GPDMA1_Channel0->CDAR = (uint32_t)dma_mic_buffer;

    /*
     * 5. Number of bytes to transfer.
     *
     * BLOCK_SIZE is currently a number of 32-bit samples,
     * so convert samples to bytes.
     */
    GPDMA1_Channel0->CBR1 = STEREO_FRAMES_PER_BLOCK * sizeof(uint32_t);

    /*
     * 6. Enable transfer-complete interrupt.
     *
     * Do not enable the channel yet. SAI configuration will
     * enable the DMA channel after the SAI request is enabled.
     */
    GPDMA1_Channel0->CCR = DMA_CCR_TCIE;

    // 7. Clear any previous channel flags.
    GPDMA1_Channel0->CFCR = 0xFFFFFFFFU;

    // 8. Enable the GPDMA1 Channel 0 interrupt.
	NVIC_ClearPendingIRQ (GPDMA1_Channel0_IRQn);
    NVIC_SetPriority (GPDMA1_Channel0_IRQn, 5U);
    NVIC_EnableIRQ (GPDMA1_Channel0_IRQn);
}

// ================================================================================
// Microphone - INMP441 Pre-Soldered I2S Omnidirectional Microphone Module
// PE12 .. SAI 1 SCK A .. clock
// PE13 .. SAI 1 FS A .. word select
// PE11 .. SAI 1 SD A .. data

void config_Mic ()
{
	// ENABLE PERIPHERAL CLOCKS (RCC)
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN; // Enable GPIOE clocks
	(void)RCC->AHB4ENR;
    
    // Configure GPIO Mode to 'Output':
		// Input(00)
		// Output(01)
		// AlterFunc(10)
		// Analog(11) <-- Alternate Function Mode
	GPIOE->MODER &= ~(GPIO_MODER_MODE11 | GPIO_MODER_MODE12 | GPIO_MODER_MODE13);
	GPIOE->MODER |= (GPIO_MODER_MODE11_1 | GPIO_MODER_MODE12_1 | GPIO_MODER_MODE13_1);

    // Configure Output Speed to Very High Speed
    GPIOE->OSPEEDR |= (GPIO_OSPEEDR_OSPEED11 | GPIO_OSPEEDR_OSPEED12 | GPIO_OSPEEDR_OSPEED13);

    // Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
	GPIOE->OTYPER &= ~(GPIO_OTYPER_OT11 | GPIO_OTYPER_OT12 | GPIO_OTYPER_OT13);

	// Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
	GPIOE->PUPDR &= ~(GPIO_PUPDR_PUPD11 | GPIO_PUPDR_PUPD12 | GPIO_PUPDR_PUPD13);

    // Set Alternate Function Mappings for SAI1 (AF13)
    // PE11 (AFRH index for pin 9: bits [7:4])
    GPIOE->AFR[1] &= ~( GPIO_AFRH_AFSEL11 | GPIO_AFRH_AFSEL12 | GPIO_AFRH_AFSEL13 );
    GPIOE->AFR[1] |=  (10U << GPIO_AFRH_AFSEL11_Pos)
				| (10U << GPIO_AFRH_AFSEL12_Pos)
				| (10U << GPIO_AFRH_AFSEL13_Pos);
}

// ================================================================================
// SAI2 Block B Configuration (Microphone - Synchronous Master/Transmitter)

void config_SAI_Mic (void)
{
	// Select PCLK2 for SAI2 and enable SAI2 bus clock
    RCC->CCIPR7  &= ~RCC_CCIPR7_SAI2SEL_Msk;
    RCC->APB2ENR |= RCC_APB2ENR_SAI2EN;
    (void)RCC->APB2ENR;
    
    // Disable SAI2 Block B before modifying configuration registers
    SAI2_Block_B->CR1 &= ~SAI_xCR1_SAIEN;
    while ((SAI2_Block_B->CR1 & SAI_xCR1_SAIEN) != 0U) {}


    // Mode = 01 .. Master Receiver
    // DS = 110 .. 24-bit audio data
    // MCKDIV = 10
    // Set as Master Receiver (MODE = 01)
    SAI2_Block_B->CR1 = 
		SAI_xCR1_MODE_0
		| SAI_xCR1_DS_2 
		| SAI_xCR1_DS_1 
		| (10U << SAI_xCR1_MCKDIV_Pos);

    /*
     * I2S frame:
     *   Frame length:        64 bits
     *   Active frame length: 32 bits
     *   Frame sync defined
     *   Frame sync before first bit
     */
     SAI2_Block_B->FRCR = 
		(((64 - 1) << SAI_xFRCR_FRL_Pos) & SAI_xFRCR_FRL_Msk)
        | (((32 - 1) << SAI_xFRCR_FSALL_Pos) & SAI_xFRCR_FSALL_Msk)
		| SAI_xFRCR_FSDEF
		| SAI_xFRCR_FSOFF;

    // Configure protocol, data size (e.g., 24-bit or 16-bit in a 32-bit slot), etc.
    // Configure two 32-bit slots
    // SLOTEN .. enable slots 0 and 1
    // NBSLOT .. Two slots per frame
    // SLOTSZ .. 32-bit slot size

    SAI2_Block_B->SLOTR =
          (3U << SAI_xSLOTR_SLOTEN_Pos)  
        | (1U << SAI_xSLOTR_NBSLOT_Pos)  
        | (2U << SAI_xSLOTR_SLOTSZ_Pos); 

    SAI2_Block_B->CR2   = SAI_xCR2_FTH_2; // FIFO threshold = 1/2 full
    SAI2_Block_B->CLRFR = 0xFFFFFFFFU;

    // Enable DMA request out of SAI1
    SAI2_Block_B->CR1 |= SAI_xCR1_DMAEN;

    GPDMA1_Channel0->CCR |= DMA_CCR_EN;

    // Enable SAI1
    SAI2_Block_B->CR1 |= SAI_xCR1_SAIEN;
}

// ================================================================================
/* Direct DMA1 Channel 0 Interrupt Handler (Microphone continuous stream) */

void GPDMA1_CH0_IRQHandler(void)
{
    uint32_t csr = GPDMA1_Channel0->CSR;

    if ((csr & DMA_CSR_TCF) != 0U)
    {
        GPDMA1_Channel0->CCR &= ~DMA_CCR_EN;
        while ((GPDMA1_Channel0->CCR & DMA_CCR_EN) != 0U) {}

        GPDMA1_Channel0->CFCR = DMA_CFCR_TCF | DMA_CFCR_HTF;

        // Invalidate D-Cache so CPU reads fresh DMA data from physical SRAM
        SCB_InvalidateDCache_by_Addr
		(
			(uint32_t *) dma_mic_buffer,
			(int32_t) (STEREO_FRAMES_PER_BLOCK * sizeof(uint32_t))
		);
        __DSB();

		 if (audio_state == STATE_STREAMING_TX)
        {
            for (uint32_t i = 0U; i < STEREO_FRAMES_PER_BLOCK; i++)
            {
                recorded_track[i] = dma_mic_buffer[i];
            }
            mic_live_block_ready = true;
        }
        
        // Re-arm Channel 0 for next block
        GPDMA1_Channel0->CSAR = (uint32_t)&SAI2_Block_B->DR;
        GPDMA1_Channel0->CDAR = (uint32_t)dma_mic_buffer;
        GPDMA1_Channel0->CBR1 = STEREO_FRAMES_PER_BLOCK * sizeof(uint32_t);
        __DSB();
        GPDMA1_Channel0->CCR  = DMA_CCR_TCIE | DMA_CCR_EN;
    }

    if ((csr & (DMA_CSR_USEF | DMA_CSR_ULEF | DMA_CSR_DTEF)) != 0U)
    {
        GPDMA1_Channel0->CFCR = DMA_CFCR_USEF | DMA_CFCR_ULEF | DMA_CFCR_DTEF;
    }
}

// ================================================================================

void Microphone_Init (void)
{
	if (bInited)
		return;

	if (!Audio_Clock_Init())
		while (1);

	config_DMA_Mic ();
	config_Mic ();
	// Configure 48 kHz audio clock
	config_SAI_Mic ();
	__enable_irq ();

	bInited = true;
}

