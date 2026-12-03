#include "stm32n657xx.h"
#include "Ethernet.h"
#include "Commands.h"
#include "Button.h"
#include "LEDs.h"
#include "HeartBeat.h"

/*
 * STM32N657 ETH1/RMII bring-up based on RM0486 and the live
 * NUCLEO-N6570/Mongoose example. This module intentionally stops at 
 * MDIO and Physical Layer 1 device in the OSI Model (PHY) diagnostics.
 * 
 * Ethernet descriptors and packet DMA will be added after the Physical
 * Layer (PHY) responds.
 * 
 * OSI .. Open Systems Inerconnect Model for 7 Layer Networking
 * PHY .. Physical Layer 1
 * MAC .. Media Access Control Layer 2
 * RMII .. Reduced Media Independent Interface
 * 
 */

// =====================================================================
/*
Ethernet Port - CN11 / RJ45
https://www.microchip.com/en-us/product/lan8742a 
https://ww1.microchip.com/downloads/en/DeviceDoc/DS_LAN8742_00001989A.pdf 

 - PF07 - RM11 Reference Clock
 - PF04 - RMII MDIO
 - PG11 - RMII MDC
 - PF10 - RMII RX data valid
 - PF14 - RMII RX D0
 - PF15 - RMII RX D1
 - PF11 - RMII TX data enable
 - PF12 - RMII TX D0
 - PF13 - RMII TX D1
*/

// =====================================================================

// The live example derives the ETH1 kernel clock from PLL1 through IC12. 
#define ETHERNET_PLL1_FREQUENCY         1600000000UL
#define ETHERNET_TARGET_FREQUENCY       100000000UL
#define ETHERNET_IC12_DIV       \        
	((ETHERNET_PLL1_FREQUENCY + ETHERNET_TARGET_FREQUENCY - 1UL) / \
			ETHERNET_TARGET_FREQUENCY)

// ETH_MACMDIOAR fields from RM0486. 
#define ETHERNET_MDIOAR_PA_Pos          21U
#define ETHERNET_MDIOAR_RDA_Pos         16U
#define ETHERNET_MDIOAR_CR_Pos          8U
#define ETHERNET_MDIOAR_GOC_Pos         2U
#define ETHERNET_MDIOAR_GB              (1UL << 0U)
#define ETHERNET_MDIOAR_CR_Msk          (0xFUL << ETHERNET_MDIOAR_CR_Pos)
#define ETHERNET_MDIOAR_PA_Msk          (0x1FUL << ETHERNET_MDIOAR_PA_Pos)
#define ETHERNET_MDIOAR_RDA_Msk         (0x1FUL << ETHERNET_MDIOAR_RDA_Pos)
#define ETHERNET_MDIOAR_GOC_Msk         (3UL << ETHERNET_MDIOAR_GOC_Pos)
#define ETHERNET_MDIOAR_GOC_WRITE       (1UL << ETHERNET_MDIOAR_GOC_Pos)
#define ETHERNET_MDIOAR_GOC_READ        (3UL << ETHERNET_MDIOAR_GOC_Pos)

#define ETHERNET_PHY_REG_BCR            0U
#define ETHERNET_PHY_REG_BSR            1U
#define ETHERNET_PHY_REG_PHYID1         2U
#define ETHERNET_PHY_REG_PHYID2         3U

#define ETHERNET_PHY_BSR_LINK_STATUS    (1UL << 2U)

/* ============================================================================
 * STM32N657 ETH1 Normal TX/RX DMA Descriptors (RM0486)
 * ============================================================================ */

typedef struct
{
    volatile uint32_t TDES0;
    volatile uint32_t TDES1;
    volatile uint32_t TDES2;
    volatile uint32_t TDES3;
} Ethernet_TxDesc_t;

typedef struct
{
    volatile uint32_t RDES0;
    volatile uint32_t RDES1;
    volatile uint32_t RDES2;
    volatile uint32_t RDES3;
} Ethernet_RxDesc_t;

// ============================================================================

#define ETHERNET_TX_DESC_CNT  4U
#define ETHERNET_RX_DESC_CNT  32U

#define ETHERNET_TDES3_OWN     (1UL << 31U)
#define ETHERNET_TDES3_FD      (1UL << 29U)
#define ETHERNET_TDES3_LD      (1UL << 28U)

#define ETHERNET_RDES3_OWN     (1UL << 31U)
#define ETHERNET_RDES3_BUF1V   (1UL << 24U)
#define ETHERNET_RDES3_FD      (1UL << 29U)
#define ETHERNET_RDES3_LD      (1UL << 28U)
#define ETHERNET_RDES3_ES      (1UL << 15U)
#define ETHERNET_RDES3_PL_Msk  0x00007FFFUL

static __attribute__((aligned(32))) Ethernet_TxDesc_t tx_descs[ETHERNET_TX_DESC_CNT];
static __attribute__((aligned(32))) Ethernet_RxDesc_t rx_descs[ETHERNET_RX_DESC_CNT];

static __attribute__((aligned(32))) uint8_t tx_bufs [ETHERNET_TX_DESC_CNT] [ETHERNET_MAX_FRAME_SIZE];
static __attribute__((aligned(32))) uint8_t rx_bufs [ETHERNET_RX_DESC_CNT] [ETHERNET_MAX_FRAME_SIZE];

static uint32_t tx_idx = 0U;
static uint32_t rx_idx = 0U;

static uint16_t audio_tx_seq = 0U;

uint8_t  local_mac[6] = { 0x02U, 0x00U, 0x00U, 0x00U, 0x00U, 0x01U };


static uint32_t active_phy_addr = 0U;
static bool     eth_link_state  = false;
static uint32_t last_link_chk   = 0U;

// =============================================================================

static void Ethernet_Build_Unique_MAC (void)
{
    // STM32N6 96-bit UID
    const uint32_t *uid = (const uint32_t *)0x56009014UL; 
    
    // Locally administered unicast
    local_mac[0] = 0x02U; 
    local_mac[1] = (uint8_t)(uid[0] & 0xFFU);
    local_mac[2] = (uint8_t)((uid[0] >> 8U) & 0xFFU);
    local_mac[3] = (uint8_t)((uid[0] >> 16U) & 0xFFU);
    local_mac[4] = (uint8_t)(uid[1] & 0xFFU);
    local_mac[5] = (uint8_t)(uid[2] & 0xFFU);
}

// =============================================================================

static void Ethernet_Clock_Init(void)
{
    // 1. Hold ETH1 in reset while configuring its clock tree
    RCC->AHB5RSTSR = RCC_AHB5RSTSR_ETH1RSTS;
    (void)RCC->AHB5RSTSR;

    // 2. Configure IC12 divider (PLL1 / 16 = 100 MHz): Clear first, then Set
    RCC->IC12CFGR &= ~(RCC_IC12CFGR_IC12SEL | RCC_IC12CFGR_IC12INT);
    RCC->IC12CFGR |=  RCC_IC12CFGR_IC12SEL_1 |
                      (((ETHERNET_IC12_DIV - 1UL) << RCC_IC12CFGR_IC12INT_Pos) &
                       RCC_IC12CFGR_IC12INT);

    RCC->DIVENSR = RCC_DIVENSR_IC12ENS;
    (void)RCC->DIVENR;

    // 3. Configure ETH1 kernel & RMII clock muxes: Clear first, then Set
    RCC->CCIPR2 &= ~(RCC_CCIPR2_ETH1CLKSEL |
                     RCC_CCIPR2_ETH1SEL |
                     RCC_CCIPR2_ETH1REFCLKSEL |
                     RCC_CCIPR2_ETH1GTXCLKSEL);
    RCC->CCIPR2 |=  RCC_CCIPR2_ETH1CLKSEL_1 |
                    RCC_CCIPR2_ETH1SEL_2;
    (void)RCC->CCIPR2;

    // 4. Enable AHB5 ETH1 bus clocks and release ETH1 from reset
    RCC->AHB5ENSR = RCC_AHB5ENSR_ETH1MACENS |
                    RCC_AHB5ENSR_ETH1TXENS |
                    RCC_AHB5ENSR_ETH1RXENS |
                    RCC_AHB5ENSR_ETH1ENS;
    (void)RCC->AHB5ENR;

    RCC->AHB5RSTCR = RCC_AHB5RSTCR_ETH1RSTC;
    (void)RCC->AHB5RSTSR;
}

// =============================================================================

static void Ethernet_set_GPIO (GPIO_TypeDef *port, uint32_t pin)
{
    uint32_t shift = (pin & 7U) * 4U;
    uint32_t mode_shift = pin * 2U;

    // Configure GPIO Mode to 'Output':
		// Input(00) <-- set to input
		// Output(01)
		// AlterFunc(10)
		// Analog(11)
    port->MODER &= ~(3UL << mode_shift);
    port->MODER |=  (2UL << mode_shift);       

    // Configure GPIO Output Type to 'Push-Pull':
		// Output push-pull (0) <-- set to push pull
		// Output open drain (1)
    port->OTYPER &= ~(1UL << pin);            

	// Configure Port Speed
    port->OSPEEDR &= ~(3UL << mode_shift);
    port->OSPEEDR |=  (3UL << mode_shift);     

	// Configure GPIO Pull-Up/Pull-Down to 'No Pull-up or Pull-down':
		// No pull-up, pull-down (00) <-- set to no pull up / down
		// Pull-up (01)
		// Pull-down (10)
		// Reserved (11)
    port->PUPDR &= ~(3UL << mode_shift);       

	// Configure Alternate Functions
    port->AFR[pin >> 3U] &= ~(0xFUL << shift);
    port->AFR[pin >> 3U] |=
        (ETHERNET_GPIO << shift);
}

// =============================================================================

static void Ethernet_GPIO_Init (void)
{
    // RMII pins from the live NUCLEO-N6570 example.
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOFEN |
                    RCC_AHB4ENR_GPIOGEN;
    (void)RCC->AHB4ENR;

    Ethernet_set_GPIO (GPIOF, 4U);       // Ethernet_MDIO 
    Ethernet_set_GPIO (GPIOF, 5U);       // Ethernet_CLK 
    Ethernet_set_GPIO (GPIOF, 7U);       // Ethernet_RMII_REF_CLK 
    Ethernet_set_GPIO (GPIOF, 10U);      // Ethernet_RMII_CRS_DV 
    Ethernet_set_GPIO (GPIOF, 11U);      // Ethernet_RMII_TX_EN 
    Ethernet_set_GPIO (GPIOF, 12U);      // Ethernet_RMII_TXD0 
    Ethernet_set_GPIO (GPIOF, 13U);      // Ethernet_RMII_TXD1 
    Ethernet_set_GPIO (GPIOF, 14U);      // Ethernet_RMII_RXD0 
    Ethernet_set_GPIO (GPIOF, 15U);      // Ethernet_RMII_RXD1 
    Ethernet_set_GPIO (GPIOG, 11U);      // Ethernet_MDC 
}

// =============================================================================

static void Ethernet_Set_Secure_Privileges (void)
{
    // Same ETH1 RIF assignment used by the live NUCLEO example. 
    const uint32_t master_index = 6U;
    const uint32_t slave_index = 0x1000001CU;
    const uint32_t slave_reg = (slave_index >> 28U) & 0xFU;
    const uint32_t slave_mask = 1UL << (slave_index & 0x1FU);

    RIFSC->RIMC_ATTRx[master_index] =
        (1UL << RIFSC_RIMC_ATTRx_MCID_Pos) |
        RIFSC_RIMC_ATTRx_MSEC |
        RIFSC_RIMC_ATTRx_MPRIV;
        
    RIFSC->RISC_SECCFGRx [slave_reg] |= slave_mask;
    RIFSC->RISC_PRIVCFGRx [slave_reg] |= slave_mask;
}

// =============================================================================

bool Ethernet_Init (void)
{
	// Configure RMII GPIO pins (AF11) and RIFSC security BEFORE 
	// releasing ETH1 reset
    Ethernet_GPIO_Init();
    Ethernet_Set_Secure_Privileges ();
    __DSB();

    // Start ETH1 clocks and release ETH1 from reset
    Ethernet_Clock_Init();

	/*
	 * ETH1->MACMDIOAR is a MAC peripheral register used to configure the 
	 * MDC management clock divider for talking to the external LAN8742A 
	 * PHY, not an RCC system clock register
	 
	 * Set MDC management clock divider (~2.38 MHz) 

     * 100 MHz eth_hclk / 42 = approximately 2.38 MHz MDC.
     */
    ETH1->MACMDIOAR = (0U << ETHERNET_MDIOAR_CR_Pos);
    
  	// Scan MDIO bus for LAN8742A PHY and initialize MAC + DMA rings 
  	// Get Ethernet Adapter MAC Address
    uint32_t phy_addr = 0U, phy_id1 = 0U, phy_id2 = 0U;
    if (!Ethernet_Find_PHY (&phy_addr, &phy_id1, &phy_id2))
        return false;

    active_phy_addr = phy_addr;
	eth_link_state  = Ethernet_MAC_DMA_Init(phy_addr);
	return eth_link_state;
}

// =============================================================================

static bool Ethernet_MDIO_Wait_Ready (void)
{
    for (uint32_t timeout = 0U;
         timeout < ETHERNET_MDIO_TIMEOUT;
         timeout++)
    {
        if ((ETH1->MACMDIOAR & ETHERNET_MDIOAR_GB) == 0U)
            return true;
    }

    return false;
}

bool Ethernet_MDIO_Read 
	(uint32_t phy_address, uint32_t phy_register, uint32_t *value)
{
    if ((value == NULL) || (phy_address > 31U) || (phy_register > 31U))
        return false;

    if (!Ethernet_MDIO_Wait_Ready())
        return false;

    uint32_t address = ETH1->MACMDIOAR;
    
    address &= ~(ETHERNET_MDIOAR_PA_Msk |
    		ETHERNET_MDIOAR_RDA_Msk |
			ETHERNET_MDIOAR_GOC_Msk |
			ETHERNET_MDIOAR_GB);
    
    address |= (phy_address << ETHERNET_MDIOAR_PA_Pos) |
               (phy_register << ETHERNET_MDIOAR_RDA_Pos) |
			   ETHERNET_MDIOAR_GOC_READ |
			   ETHERNET_MDIOAR_GB;

    ETH1->MACMDIOAR = address;

    if (!Ethernet_MDIO_Wait_Ready())
        return false;

    *value = ETH1->MACMDIODR & 0xFFFFUL;
    return true;
}

bool Ethernet_MDIO_Write 
	(uint32_t phy_address, uint32_t phy_register, uint32_t value)
{
    if ((phy_address > 31U) || (phy_register > 31U))
        return false;

    if (!Ethernet_MDIO_Wait_Ready())
        return false;

    ETH1->MACMDIODR = value & 0xFFFFUL;

    uint32_t address = ETH1->MACMDIOAR;
    
    address &= ~(ETHERNET_MDIOAR_PA_Msk |
    		ETHERNET_MDIOAR_RDA_Msk |
			ETHERNET_MDIOAR_GOC_Msk |
			ETHERNET_MDIOAR_GB);
    
    address |= (phy_address << ETHERNET_MDIOAR_PA_Pos) |
               (phy_register << ETHERNET_MDIOAR_RDA_Pos) |
			   ETHERNET_MDIOAR_GOC_WRITE |
			   ETHERNET_MDIOAR_GB;

    ETH1->MACMDIOAR = address;
    return Ethernet_MDIO_Wait_Ready();
}

// =============================================================================

bool Ethernet_Find_PHY
	(uint32_t *phy_address, uint32_t *phy_ID1, uint32_t *phy_ID2)
{
    if ((phy_address == NULL) || (phy_ID1 == NULL) || (phy_ID2 == NULL))
        return false;

    for (uint32_t address = 0U;
         address < ETHERNET_PHY_SCAN_MAX;
         address++)
    {
        uint32_t id1;
        uint32_t id2;

        if (!Ethernet_MDIO_Read (address, ETHERNET_PHY_REG_PHYID1, &id1) ||
            !Ethernet_MDIO_Read (address, ETHERNET_PHY_REG_PHYID2, &id2))
            continue;

        if ((id1 == 0U) || (id1 == 0xFFFFU) ||
            (id2 == 0U) || (id2 == 0xFFFFU))
            continue;

        *phy_address = address;
        *phy_ID1 = id1;
        *phy_ID2 = id2;
        
        return true;
    }

    return false;
}

// =============================================================================

bool Ethernet_Read_PHY_Diagnostics
	(uint32_t phy_address, Ethernet_PHY_Diagnostics *diagnostics)
{
    if (diagnostics == NULL)
        return false;

    diagnostics->phy_address = phy_address;

    return 
    		Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_PHYID1, &diagnostics->phy_ID1) &&
			Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_PHYID2, &diagnostics->phy_ID2) &&
			Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_BCR, &diagnostics->basic_control) &&
			Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_BSR, &diagnostics->basic_status);
}

bool Ethernet_PHY_Link_Up (uint32_t phy_address)
{
    uint32_t status;

    // BSR link status is latched-low; read twice for the current state. 
    if (!Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_BSR, &status))
        return false;

    if (!Ethernet_MDIO_Read (phy_address, ETHERNET_PHY_REG_BSR, &status))
        return false;

    return (status & ETHERNET_PHY_BSR_LINK_STATUS) != 0U;
}

// =============================================================================

bool Ethernet_MAC_DMA_Init (uint32_t phy_address)
{
    Ethernet_Build_Unique_MAC();

    // Software reset ETH1 DMA 
    ETH1->DMAMR |= ETH_DMAMR_SWR;
    for (uint32_t timeout = 0U; timeout < 1000000U; timeout++)
    {
        if ((ETH1->DMAMR & ETH_DMAMR_SWR) == 0U)
            break;
    }
    if ((ETH1->DMAMR & ETH_DMAMR_SWR) != 0U)
        return false;

    // Wait up to ~3 seconds for LAN8742A Link Up 
    bool link_ok = false;
    for (uint32_t i = 0U; i < 300U; i++)
    {
        if (Ethernet_PHY_Link_Up(phy_address))
        {
            link_ok = true;
            break;
        }
        for (volatile uint32_t d = 0U; d < 500000U; d++) {}
    }

    // Program MAC Address 0 and enable Receive All (broadcast/unicast) 
    ETH1->MACA0HR = ((uint32_t)(*(local_mac + 5U)) << 8U) |
                    (uint32_t)(*(local_mac + 4U));

    ETH1->MACA0LR = ((uint32_t)(*(local_mac + 3U)) << 24U) |
                    ((uint32_t)(*(local_mac + 2U)) << 16U) |
                    ((uint32_t)(*(local_mac + 1U)) << 8U)  |
                    (uint32_t)(*(local_mac + 0U));

    ETH1->MACPFR = ETH_MACPFR_RA;

    // 100 Mbps Full Duplex
    ETH1->MACCR = ETH_MACCR_FES | ETH_MACCR_DM | ETH_MACCR_PS;

    // Store-and-forward mode on MTL Queue 0 TX and RX 
    // with 2048-byte queue size (TQS=7, RQS=7)
    ETH1->MTL_QUEUE[0].MTLTXQOMR = ETH_MTLTXQxOMR_TSF |
                                ETH_MTLTXQxOMR_TXQEN_EN |
                                (7UL << ETH_MTLTXQxOMR_TQS_Pos);

    ETH1->MTL_QUEUE[0].MTLRXQOMR = ETH_MTLRXQxOMR_RSF |
                                (7UL << ETH_MTLRXQxOMR_RQS_Pos);

    // Enable MAC RX Queue 0 for generic / raw frames (RXQ0EN = 2) 
    ETH1->MACRXQC0R = ETH_MACRXQC0R_RXQ0EN_GT;

    // Initialize TX & RX Descriptor Rings
    for (uint32_t i = 0U; i < ETHERNET_TX_DESC_CNT; i++)
    {
        tx_descs[i].TDES0 = 0U;
        tx_descs[i].TDES1 = 0U;
        tx_descs[i].TDES2 = 0U;
        tx_descs[i].TDES3 = 0U;
    }

    for (uint32_t i = 0U; i < ETHERNET_RX_DESC_CNT; i++)
    {
        rx_descs[i].RDES0 = (uint32_t)rx_bufs[i];
        rx_descs[i].RDES1 = 0U;
        rx_descs[i].RDES2 = 0U;
        rx_descs[i].RDES3 = ETHERNET_RDES3_OWN | ETHERNET_RDES3_BUF1V;
    }

    tx_idx = 0U;
    rx_idx = 0U;

    SCB_CleanDCache_by_Addr((uint32_t *)tx_descs, sizeof(tx_descs));
    SCB_CleanDCache_by_Addr((uint32_t *)rx_descs, sizeof(rx_descs));
    __DSB();

    // Load DMA Channel 0 Ring Base Addresses, Lengths, and Tail Pointers
    ETH1->DMA_CH[0].DMACTXDLAR = (uint32_t) &tx_descs [0];
    ETH1->DMA_CH[0].DMACTXRLR  = ETHERNET_TX_DESC_CNT - 1U;

    ETH1->DMA_CH[0].DMACRXDLAR = (uint32_t)&rx_descs[0];
    ETH1->DMA_CH[0].DMACRXRLR  = ETHERNET_RX_DESC_CNT - 1U;
    ETH1->DMA_CH[0].DMACRXDTPR = (uint32_t)&rx_descs[ETHERNET_RX_DESC_CNT - 1U];

    // Start MAC TX/RX and DMA Channel 0 TX/RX
    ETH1->MACCR              |= ETH_MACCR_TE | ETH_MACCR_RE;
    ETH1->DMA_CH[0].DMACTXCR |= ETH_DMACxTXCR_ST;
    
    ETH1->DMA_CH[0].DMACRXCR = ETH_DMACxRXCR_SR 
		| (0x3FF8U & ETH_DMACxRXCR_RBSZ_Msk);

	// allow ethernet power to stablize before using the port.
	for (volatile uint32_t d = 0U; d < 2000000U; d++) {}
    
    return link_ok;
}

// =============================================================================
// Raw Layer-2 Frame TX / RX

bool Ethernet_Send_Frame (const void *frame, uint16_t length)
{
    if ((frame == NULL) || (length == 0U) || (length > ETHERNET_MAX_FRAME_SIZE))
        return false;

    Ethernet_TxDesc_t *desc = &tx_descs[tx_idx];
    SCB_InvalidateDCache_by_Addr((uint32_t *)desc, sizeof(*desc));
    __DSB();

    if ((desc->TDES3 & ETHERNET_TDES3_OWN) != 0U)
        return false;

    uint8_t *dst = tx_bufs[tx_idx];
    const uint8_t *src = (const uint8_t *)frame;
    for (uint16_t i = 0U; i < length; i++)
        dst[i] = src[i];

    SCB_CleanDCache_by_Addr ((uint32_t *)dst, ETHERNET_MAX_FRAME_SIZE);

    desc->TDES0 = (uint32_t)dst;
    desc->TDES1 = 0U;
    desc->TDES2 = (uint32_t)length;
    desc->TDES3 = ETHERNET_TDES3_OWN | ETHERNET_TDES3_FD | ETHERNET_TDES3_LD | (uint32_t) length;

    SCB_CleanDCache_by_Addr((uint32_t *)desc, sizeof(*desc));
    __DSB();

    tx_idx = (tx_idx + 1U) % ETHERNET_TX_DESC_CNT;

    // Advance DMA Channel 0 TX tail pointer to trigger transmission
    ETH1->DMA_CH[0].DMACTXDTPR = (uint32_t)&tx_descs[tx_idx];
    return true;
}

uint16_t Ethernet_Receive_Frame (void *out_frame, uint16_t max_length)
{
    Ethernet_RxDesc_t *desc = &rx_descs[rx_idx];
    SCB_InvalidateDCache_by_Addr((uint32_t *)desc, sizeof(*desc));
    __DSB();

    if ((desc->RDES3 & ETHERNET_RDES3_OWN) != 0U)
        return 0U;

	volatile uint32_t dbg_rdes3 = desc->RDES3;
    if ((dbg_rdes3 & ETHERNET_RDES3_PL_Msk) > 200U)
        __NOP(); // <-- SET BREAKPOINT HERE! Ignores 60-byte ARP packets!
    
    uint16_t frame_len = 0U;
    if (((desc->RDES3 & ETHERNET_RDES3_ES) == 0U) &&
        ((desc->RDES3 & ETHERNET_RDES3_FD) != 0U) &&
        ((desc->RDES3 & ETHERNET_RDES3_LD) != 0U))
    {
        uint32_t pkt_len = desc->RDES3 & ETHERNET_RDES3_PL_Msk;
        if (pkt_len > 4U) pkt_len -= 4U;
        if (pkt_len > max_length) pkt_len = max_length;

        SCB_InvalidateDCache_by_Addr ((uint32_t *)rx_bufs[rx_idx], ETHERNET_MAX_FRAME_SIZE);
        __DSB();

        uint8_t *dst = (uint8_t *)out_frame;
        const uint8_t *src = rx_bufs[rx_idx];
        for (uint32_t i = 0U; i < pkt_len; i++)
            dst[i] = src[i];

        frame_len = (uint16_t)pkt_len;
    }

    // Re-arm RX descriptor for hardware DMA
    desc->RDES0 = (uint32_t)rx_bufs[rx_idx];
    desc->RDES1 = 0U;
    desc->RDES2 = 0U;
    desc->RDES3 = ETHERNET_RDES3_OWN | ETHERNET_RDES3_BUF1V;

    SCB_CleanDCache_by_Addr((uint32_t *)desc, sizeof(*desc));
    __DSB();

    rx_idx = (rx_idx + 1U) % ETHERNET_RX_DESC_CNT;

	// Set tail pointer to the NEW current descriptor so DMA always 
	// has available room
    ETH1->DMA_CH[0].DMACRXDTPR = (uint32_t)&rx_descs[rx_idx];
    ETH1->DMA_CH[0].DMACSR     = (1UL << 7U);
    
    return frame_len;
}

// =============================================================================
// Intercom Protocol API (Control Commands + Live Audio Stream)

static void Ethernet_Fill_Header
	(Ethernet_Frame_t *frame, CallState cmd, uint8_t src_id,
	uint8_t dst_id, uint16_t seq, uint16_t word_count)
{
	for (uint8_t i = 0U; i < 6U; i++)
	{
		frame->dst_mac[i] = 0xFFU;
		frame->src_mac[i] = local_mac[i];
	}

	frame->ethertype_be = 0xB588U;
	frame->cmd          = (uint32_t)cmd;
	frame->src_ID       = src_id;
	frame->dst_ID       = dst_id;
	frame->seq_num      = seq;
	frame->word_count   = word_count;
}

bool Ethernet_Send_Command (CallState cmd, uint8_t src_id, uint8_t dst_id)
{
	static Ethernet_Frame_t tx_cmd_frame;
	Ethernet_Fill_Header(&tx_cmd_frame, cmd, src_id, dst_id, 0U, 0U);

	// Pad control packet to 64 bytes (minimum standard Ethernet 
	// frame length)
	for (uint8_t i = 0U; i < 10U; i++)
		tx_cmd_frame.samples[i] = 0;
		
	return Ethernet_Send_Frame (&tx_cmd_frame, 64U);
}

bool Ethernet_Send_Audio 
	(const int32_t *track, uint32_t total_words, uint8_t src_id, uint8_t dst_id)
{
    static Ethernet_Frame_t tx_audio_frame;
    Ethernet_Fill_Header 
		(
			&tx_audio_frame, 
			CMD_AUDIO,
			src_id, 
			dst_id, 
			audio_tx_seq++, 
			ETHERNET_AUDIO_WORDS_PER_PKT
		);
    
    for (uint16_t w = 0U; w < ETHERNET_AUDIO_WORDS_PER_PKT; w++)
		tx_audio_frame.samples [w] = track [w];
	
	uint16_t total_bytes
		= (uint16_t) (ETHERNET_FRAME_HEADER_SIZE
		+ (ETHERNET_AUDIO_WORDS_PER_PKT * sizeof(int32_t)) );
		
	return Ethernet_Send_Frame (&tx_audio_frame, total_bytes);
}

void Ethernet_Poll_Intercom (Ethernet_Callback_t callback)
{
	static Ethernet_Frame_t rx_frame;
	if (callback == NULL)
		return;
	
	while (true)
	{
		uint16_t len = Ethernet_Receive_Frame (&rx_frame, sizeof (rx_frame));
		if (len == 0U)
			break;
			
		if ((len < ETHERNET_FRAME_HEADER_SIZE) || (rx_frame.ethertype_be != 0xB588U))
			continue;
			
		callback (&rx_frame);
	}
}

// =============================================================================

bool Ethernet_Poll_Receive_AudioTrack 
	(int32_t *track, uint32_t max_words, uint32_t *out_total_words)
{
    static Ethernet_Frame_t rx_frame;
    static uint32_t rx_write_idx = 0U;
	static uint32_t idle_polls   = 0U;
	 
	while (1)
	{
		uint16_t len = Ethernet_Receive_Frame (&rx_frame, sizeof(rx_frame));
		if (len == 0U)
        {
			// Turn Red LED (PG10) off when no packets are being recieved
			if ((rx_write_idx > 0U) && (++idle_polls > 15000U))
            {
                // Turn Red LED off
                Red_Off();
                *out_total_words = rx_write_idx;
                rx_write_idx = 0U;
                idle_polls   = 0U;
                return true;
            }
            return false;
		}
		
		// Skip non-audio packets (ARP, etc.) and keep draining
		if ((len < 20U) || (rx_frame.ethertype_be != 0xB588U))
            continue;

		// get_Ethernet_Diags ();

		// Turn Red LED (PG10) on during incoming audio packet 
        Red_On();
        idle_polls = 0U;

      	if (rx_frame.seq_num == 0U)
			rx_write_idx = 0U;

		for (uint16_t w = 0U; w < rx_frame.word_count; w++)
			if (rx_write_idx < max_words)
				track[rx_write_idx++] = rx_frame.samples[w];

		if ((rx_frame.seq_num + 1U) >= rx_frame.total_pkts)
		{
			// Ensure Red LED turns off cleanly when burst finishes
			Red_Off(); 
            *out_total_words = rx_write_idx;
			rx_write_idx = 0U;
			idle_polls = 0U;
			return true;
		}
	}
	
    return false;
}

// ======================================================================

bool Ethernet_Send_Packet (const int32_t *track, uint16_t seq)
{
    static Ethernet_Frame_t tx_frame;

    for (uint8_t i = 0U; i < 6U; i++)
    {
        tx_frame.dst_mac[i] = 0xFFU;
        tx_frame.src_mac[i] = *(local_mac + i);
    }
    
    tx_frame.ethertype_be = 0xB588U;
    tx_frame.seq_num      = seq;
    tx_frame.total_pkts   = 1U;
    tx_frame.word_count   = ETHERNET_AUDIO_WORDS_PER_PKT;

    for (uint16_t w = 0U; w < ETHERNET_AUDIO_WORDS_PER_PKT; w++)
        tx_frame.samples[w] = track [w];

    uint16_t bytes = (uint16_t)(20U + (ETHERNET_AUDIO_WORDS_PER_PKT * sizeof(int32_t)));
    return Ethernet_Send_Frame (&tx_frame, bytes);
}

uint16_t Ethernet_Receive_Packet (int32_t *track)
{
    static Ethernet_Frame_t rx_frame;

    uint16_t len = Ethernet_Receive_Frame(&rx_frame, sizeof(rx_frame));
    if ((len < 20U) || (rx_frame.ethertype_be != 0xB588U))
        return 0U;

    uint16_t count = rx_frame.word_count;
    if (count > ETHERNET_AUDIO_WORDS_PER_PKT)
        count = ETHERNET_AUDIO_WORDS_PER_PKT;

    for (uint16_t w = 0U; w < count; w++)
        track[w] = rx_frame.samples[w];

    return count;
}

// ======================================================================

bool Ethernet_IsLinkUp (void)
{
    return eth_link_state;
}

bool Ethernet_MonitorLink (uint32_t now_ms)
{
    if ((now_ms - last_link_chk) < 1000U)
        return eth_link_state;

    last_link_chk = now_ms;
    bool up = Ethernet_PHY_Link_Up (active_phy_addr);

    if (!up && eth_link_state)
    {
        /* Cable unplugged or switch link lost -> signal error on LEDs */
        eth_link_state = false;
        HeartBeat_setError ();
    }
    else if (up && !eth_link_state)
    {
        /* Link restored -> clear error and re-sync MAC/DMA rings */
        eth_link_state = true;
        HeartBeat_clearError ();
        Ethernet_MAC_DMA_Init (active_phy_addr);
    }

    return eth_link_state;
}
