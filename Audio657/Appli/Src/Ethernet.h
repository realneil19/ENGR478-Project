#ifndef ETHERNET_H
#define ETHERNET_H

#include "stm32n657xx.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "CallState.h"

/* The NUCLEO-N6570 live example uses RMII. */
#define ETHERNET_GPIO          11U
#define ETHERNET_PHY_SCAN_MAX  32U
#define ETHERNET_MDIO_TIMEOUT  1000000U

/* Raw Layer-2 Audio Frame Protocol (EtherType 0x88B5) */
#define ETHERNET_AUDIO_ETHERTYPE       0x88B5U
#define ETHERNET_AUDIO_WORDS_PER_PKT   256U    /* 256 int32_t words = 1024 bytes */
#define ETHERNET_MAX_FRAME_SIZE        1536U   /* 32-byte aligned buffer size */
#define ETHERNET_FRAME_HEADER_SIZE 26U

#define tx_BUFFER_SIZE 1100U
#define rx_BUFFER_SIZE 1200U

extern uint8_t local_mac[6];

typedef struct __attribute__((packed))
{
    uint8_t  dst_mac[6];		// destination MAC address
    uint8_t  src_mac[6];		// source MAC address
    uint16_t ethertype_be;    	// Network byte order 0x88B5 -> 0xB588 in LE 
    uint32_t cmd;             	// IntercomCmd_t FourCC ("IDNT", "CALL", "AUDI", etc.) 
    uint8_t  src_ID;          	// Sender BoardIDState 
    uint8_t  dst_ID;          	// Target BoardIDState (or 0xFF for broadcast) 
    uint16_t seq_num;         	// Packet sequence index (0, 1, 2...) 
    uint16_t total_pkts;      	// Total packets in this burst 
    uint16_t word_count;      	// Valid int32_t words in payload (up to 256)
    int32_t  samples [ETHERNET_AUDIO_WORDS_PER_PKT];
} Ethernet_Frame_t; 

typedef struct
{
    uint32_t phy_address;
    uint32_t phy_ID1;
    uint32_t phy_ID2;
    uint32_t basic_control;
    uint32_t basic_status;
} Ethernet_PHY_Diagnostics;

typedef void (*Ethernet_Callback_t)(const Ethernet_Frame_t *frame);

// =====================================================================

bool Ethernet_Init (void);

bool Ethernet_MDIO_Read
	(uint32_t phy_address, uint32_t phy_register, uint32_t *value);

bool Ethernet_MDIO_Write
	(uint32_t phy_address, uint32_t phy_register, uint32_t value);

bool Ethernet_Find_PHY
	(uint32_t *phy_address, uint32_t *phy_ID1, uint32_t *phy_ID2);

bool Ethernet_Read_PHY_Diagnostics
	(uint32_t phy_address,Ethernet_PHY_Diagnostics *diagnostics);

bool Ethernet_PHY_Link_Up (uint32_t phy_address);
bool Ethernet_MAC_DMA_Init (uint32_t phy_address);

// ========================================================================

/* Raw Frame Transport */
bool Ethernet_Send_Packet (const int32_t *track, uint16_t seq);
uint16_t Ethernet_Receive_Packet (int32_t *track);

bool Ethernet_Send_Frame (const void *frame, uint16_t length);
uint16_t Ethernet_Receive_Frame (void *out_frame, uint16_t max_length);

/* Intercom Protocol API (Used by Building.c & Tenant.c) */
bool Ethernet_Send_Command (CallState cmd, uint8_t src_id, uint8_t dst_id);
bool Ethernet_Send_Audio
	(const int32_t *track, uint32_t total_words, uint8_t src_id, uint8_t dst_id);
void Ethernet_Poll_Intercom (Ethernet_Callback_t callback);
// bool Ethernet_Poll_Intercom
//	(int32_t *track, uint32_t max_words, uint32_t *out_total_words);

void Ethernet_Write (const int32_t *track, uint32_t total_words);
bool Ethernet_Read (int32_t *track, uint32_t max_words, uint32_t *out_total_words);

// ========================================================================

bool Ethernet_IsLinkUp(void);
bool Ethernet_MonitorLink(uint32_t now_ms);

#endif /* ETHERNET_H */
