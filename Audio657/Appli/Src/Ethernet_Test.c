#include "stm32n657xx.h"
#include "Audio_Common.h"
#include "Microphone.h"
#include "Speaker.h"
#include "Ethernet.h"
#include "Commands.h"
#include "Button.h"
#include "LEDs.h"

// =============================================================================

void get_Ethernet_Diags (void)
{
	 // SCB_InvalidateDCache_by_Addr ((uint32_t *)rx_descs, sizeof(rx_descs));
    __DSB();

	volatile uint32_t check_ccipr2 = RCC->CCIPR2;
	volatile uint32_t check_ahb5enr = RCC->AHB5ENR;
	volatile uint32_t check_ahb5rstr = RCC->AHB5RSTR;
	volatile uint32_t check_mdioar = ETH1->MACMDIOAR;
	volatile uint32_t check_mdi_odr = ETH1->MACMDIODR;

	volatile uint32_t Ethernet_DMA_CH0_DMACSR =  ETH1->DMA_CH[0].DMACSR;
	// volatile uint32_t rx_descs0_RDES3 =  rx_descs[0].RDES3;
	// volatile uint32_t rx_idx_val =  rx_idx;
}

// =============================================================================

void Ethernet_Test_1 (void) // MDIO test
{
	volatile uint32_t phy_address = 0xFFFFFFFFU;
	volatile uint32_t phy_ID1 = 0xFFFFFFFFU;
	volatile uint32_t phy_ID2 = 0xFFFFFFFFU;

	volatile uint32_t mdio_test_value = 0U;
	volatile bool mdio_test_ok = false;
	volatile uint32_t mdioar_after_read = 0U;
	volatile uint32_t mdiodr_after_read = 0U;

	Ethernet_Init();

    mdio_test_ok = Ethernet_MDIO_Read (0U, 2U, &mdio_test_value);

    mdioar_after_read = ETH1->MACMDIOAR;
    mdiodr_after_read = ETH1->MACMDIODR;

    get_Ethernet_Diags ();

	bool found = Ethernet_Find_PHY (&phy_address, &phy_ID1, &phy_ID2);

	while (true)
		__WFI ();
}

// =============================================================================

void Ethernet_Test_2 (void) // PingPong test
{
    Ethernet_Init();
    
    uint32_t phy_addr = 0U, phy_ID1 = 0U, phy_ID2 = 0U;
    volatile bool phy_found = Ethernet_Find_PHY (&phy_addr, &phy_ID1, &phy_ID2);
    volatile bool link_up   = false;

    static uint8_t tx_pkt [tx_BUFFER_SIZE];
    static uint8_t rx_pkt [rx_BUFFER_SIZE];

    if (phy_found)
        link_up = Ethernet_MAC_DMA_Init (phy_addr);

	Red_Toggle ();

    for (uint32_t i = 0U; i < sizeof (tx_pkt); i++)
		tx_pkt[i] = 0xA5U;

    for (uint32_t i = 0U; i < 6U; i++)
    {
        tx_pkt[i]      = 0xFFU;          // Broadcast DST MAC
        tx_pkt[6U + i] = local_mac[i];   // Board's unique SRC MAC
    }

    tx_pkt[12] = 0x88U;                  // EtherType 0x88B5 (Big-Endian)
    tx_pkt[13] = 0xB5U;
    tx_pkt[14] = 'P'; 
    tx_pkt[15] = 'I'; 
    tx_pkt[16] = 'N'; 
    tx_pkt[17] = 'G';

    volatile uint32_t tx_ping_count = 0U;
    volatile uint32_t rx_ping_count = 0U;
    bool prev_btn = false;

    while (true)
    {
        // Press Btn 1 -> Send 1 controlled 64-byte PING frame
        bool btn = get_Button_state();
        if (btn && !prev_btn)
        {
            for (volatile uint32_t d = 0U; d < 200000U; d++) {}
            if (get_Button_state())
            {
                // Green LED (PG00) confirms button press & TX trigger
                Green_Toggle (); 
                if (Ethernet_Send_Frame (tx_pkt, sizeof (tx_pkt)))
                    tx_ping_count++;
            }
        }
        
        prev_btn = btn;

        // Poll RX ring -> Toggle Red LED (PG10) on any incoming 0x88B5 frame
        uint16_t len = Ethernet_Receive_Frame (rx_pkt, sizeof(rx_pkt));
        if ((len >= 18U) &&
                (rx_pkt[12] == 0x88U) && (rx_pkt[13] == 0xB5U) &&
                (rx_pkt[14] == 'P')   && (rx_pkt[18] == 0xA5U) &&
                (rx_pkt[63] == 0xA5U))
        {
            // Toggle Red LED on Board 2!
            rx_ping_count++;
            Red_Toggle (); 
        }

        (void) link_up;
    }
}

// =====================================================================
static void Ethernet_Test3_RxCallback(const Ethernet_Frame_t *frame)
{
    if ((IntercomCMDs)frame->cmd == CMD_AUDIO)
    {
        Red_On();
        Speaker_LivePushWords(frame->samples, frame->word_count);
    }
}

void Ethernet_Test_3(void)
{
    __enable_irq();
    bool speaker_streaming = false;

    while (true)
    {
        // 1. Poll incoming Ethernet frames -> push CMD_AUDIO samples into ring buffer
        Ethernet_Poll_Intercom(Ethernet_Test3_RxCallback);

        // 2. Half-duplex PTT: Hold Blue Button (PC13) to stream mic audio over Ethernet
        if (get_Button_state())
        {
            if (speaker_streaming)
            {
                speaker_streaming = false;
            }
            Green_On();
            Red_Off();
            audio_state = STATE_STREAMING_TX;

            if (mic_live_block_ready)
            {
                mic_live_block_ready = false;
                Ethernet_Send_Audio(recorded_track, ETHERNET_AUDIO_WORDS_PER_PKT, 0x01U, 0xFFU);
            }
        }
        else
        {
            // 3. Release Blue Button -> listen to incoming Ethernet voice stream
            Green_Off();
            audio_state = STATE_IDLE;

            if (!speaker_streaming && (Speaker_LiveAvailWords() >= 512U))
            {
                speaker_streaming = true;
                Speaker_StartLiveStream();
            }

            if (speaker_streaming)
            {
                if (Speaker_ServiceLiveStream())
                {
                    speaker_streaming = false;
                    Red_Off();
                }
            }
        }
    }
}

