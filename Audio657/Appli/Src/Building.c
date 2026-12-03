#include <string.h> 
#include <stdint.h> 
#include <stdbool.h> 
#include "stm32n657xx.h"
#include "HeartBeat.h"
#include "CallState.h"
#include "BoardID.h"
#include "LEDs.h"
#include "Button.h"
#include "KeyPad_3x4.h"
#include "LCD.h"
#include "Speaker.h"
#include "Microphone.h"
#include "DoorLock.h" 
#include "Ethernet.h"
#include "Commands.h"
#include "Building.h"

#include "Tests.h"

// =====================================================================

int nBoardID = BOARDID_NOTSET;
static int nTest = 0;
/*
 * 1 .. LCD test
 * 2 .. keypad 3x4 test
 * 3 .. door lock test
 * 4 .. KeyPad / LCD Test
 */

#define TENANT_01_MASK  (1U << BOARDID_TENANT_A)
#define TENANT_02_MASK  (1U << BOARDID_TENANT_B)
#define TENANT_03_MASK  (1U << BOARDID_TENANT_C)

#define MESSAGE_HELLOWWORLD		8
#define MESSAGE_WELCOME 		0
#define MESSAGE_CALLING			10
#define MESSAGE_ANSWERED		12
#define MESSAGE_DOOR_UNLOCKED 	14

static volatile CallState state       = CALL_STATE_IDLE;
static volatile uint16_t  bTenants    = 0U;
static uint32_t tenant_last_seen[16] = { 0U };
static volatile uint8_t   nCallTarget = BOARDID_NOTSET;

static uint16_t nLine     = 0U;
static uint16_t nMaxLines = 2U;
static uint32_t menu_timer_ms = 0U;
static bool     menu_timer_active = false;
static uint32_t now_ms = 0U;

// =====================================================================
static char     szLines[16][17] = 
{
    /* [0..1]   MESSAGE_WELCOME */
    "Bldg Intercom   ",
    "Prs * UP  # DOWN",

    /* [2..7]   Dynamic Tenant Scroll Slots (populated by updateLines) */
    "", "", 
    "", "", 
    "", "",

    /* [8..9] MESSAGE_HELLOWWORLD */
    "Hello World!!   ",
    "Scanning Units..",

    /* [10..11]   MESSAGE_CALLING */
    "Calling ...     ",
    "Prs 0 to Cancel ",

    /* [12..13] MESSAGE_ANSWERED */
    "Answered        ",
    "Prs Blue to Talk",

    /* [14..15] MESSAGE_DOOR_UNLOCKED */
    "Door Unlocked   ",
    "Please Enter    "
};


// =====================================================================

void reset_Display ()
{ state = CALL_STATE_IDLE; }

void clearLines (void)
{ 
	for (uint16_t i = 2U; i < 8U; i++)
        szLines[i][0] = '\0'; 
}

void updateLines (void)
{
	clearLines ();
	
	uint16_t nLines = 2u;
	
	if ((bTenants & TENANT_01_MASK) == TENANT_01_MASK)
	{
		strcpy (szLines [nLines++] , "Tenant 1");
		strcpy (szLines [nLines++] , "Press 1 to Call");
	}
	
	if ((bTenants & TENANT_02_MASK) == TENANT_02_MASK)
	{
		strcpy (szLines [nLines++] , "Tenant 2");
		strcpy (szLines [nLines++] , "Press 2 to Call");
	}
	
	if ((bTenants & TENANT_03_MASK) == TENANT_03_MASK)
	{
		strcpy (szLines [nLines++] , "Tenant 3");
		strcpy (szLines [nLines++] , "Press 3 to Call");
	}
		
	nMaxLines = nLines;
}

static void updateLCD (uint16_t top_idx)
{
    LCD_PrintLine (0U, szLines[top_idx]);
    LCD_PrintLine (1U, szLines[top_idx + 1U]);
}

// =====================================================================

void Tenant_Present (uint8_t tenant_id)
{
	if (tenant_id < 16U)
	{
		uint16_t mask = (uint16_t)(1U << tenant_id);
		bool was_present = ((bTenants & mask) != 0U);

		bTenants |= mask;
		tenant_last_seen [tenant_id] = Heartbeat_GetTickMs();

		if (!was_present)
		{
			updateLines();
			updateLCD (nLine);
		}
	}
}

// =====================================================================

void Tenant_Response (const Ethernet_Frame_t *response)
{
	/* Ignore packets meant for a different board (unless broadcast 0xFF) */
    if ((response->dst_ID != nBoardID) && (response->dst_ID != 0xFFU))
        return;
        
	switch ((IntercomCMDs) response->cmd)
	{
		case CMD_HERE: 
			Tenant_Present (response->src_ID);
			break;
			
		case CMD_AUDIO:
			if (state == CALL_STATE_ANSWERED)
			{
				Red_On();
				// Speaker Play
				Speaker_LivePushWords (response->samples, response->word_count);
			}
			break;
			
		case CMD_ANSWER: 
			if ( (state == CALL_STATE_CALL)
				|| (state == CALL_STATE_WAITING) )
				
				state = CALL_STATE_ANSWERED;
				
			break;
			
		case CMD_OPEN: 
			if ( (state == CALL_STATE_CALL) 
			|| (state == CALL_STATE_WAITING)
			|| (state == CALL_STATE_ANSWERED) )

				state = CALL_STATE_OPEN_DOOR;

			now_ms = Heartbeat_GetTickMs();
			menu_timer_ms = now_ms;
            menu_timer_active = true;

			break;
			
		case CMD_CANCEL: 
			state = CALL_STATE_CANCELLED;
			break;
	}
}

// =====================================================================

void ident_Tenants (void)
{
	// Broadcast discovery
	Ethernet_Send_Command (CMD_IDENT, (uint8_t)nBoardID, 0xFFU);
}

// =====================================================================

void KeyPad_Key (uint8_t key)
{
	switch (key)
	{
		case '*':
			if (state == CALL_STATE_IDLE)
				state = CALL_STATE_KEY_UP;
			break;
			
		case '#':
			if (state == CALL_STATE_IDLE)
				state = CALL_STATE_KEY_DOWN;
			break;
			
		case '0': 
			if ( (state == CALL_STATE_CALL)
			    || (state == CALL_STATE_WAITING) 
			    || (state == CALL_STATE_ANSWERED) )
			    
				state = CALL_STATE_CANCELLED;
				
			break;

        case '1':
            if ((state == CALL_STATE_IDLE) && ((bTenants & TENANT_01_MASK) != 0U))
            {
                nCallTarget = BOARDID_TENANT_A;
                state = CALL_STATE_CALL;
            }
            break;

        case '2':
            if ((state == CALL_STATE_IDLE) && ((bTenants & TENANT_02_MASK) != 0U))
            {
                nCallTarget = BOARDID_TENANT_B;
                state = CALL_STATE_CALL;
            }
            break;

        case '3':
            if ((state == CALL_STATE_IDLE) && ((bTenants & TENANT_03_MASK) != 0U))
            {
                nCallTarget = BOARDID_TENANT_C;
                state = CALL_STATE_CALL;
            }
            break;
	}
}

// =====================================================================

void Building_Init (int nID)
{	
	nBoardID = nID;

    LCD_Init();
    if (nTest == 1) LCD_Test ();

    KeyPad_3x4_Init();
    if (nTest == 2) KeyPad_3x4_Test ();

    DoorLock_Init();
    if (nTest == 3) DoorLock_Test ();

    if (nTest == 4) KeyPad_LCD_Test ();
}

// =====================================================================

void Building_Run (void)
{
	updateLines ();
	
	// Display Welcome Message
	updateLCD (MESSAGE_WELCOME);
	
	uint8_t prev_key = 0xFFU;
	nLine = 0;

	// Determine how many tenants are online
	ident_Tenants ();
	
	state = CALL_STATE_SCANNING_UNITS;
	CallState prev_state = CALL_STATE_CANCELLED;
	
	bool speaker_streaming = false;

	while (true)
	{
		now_ms = Heartbeat_GetTickMs();

		// =========================================
		// determine if the link went down

		Ethernet_MonitorLink (now_ms);

		// =========================================

		static uint32_t last_ident_ms = 0U;

		if ((state == CALL_STATE_IDLE) && ((now_ms - last_ident_ms) >= 3000U))
		{
			last_ident_ms = now_ms;
			ident_Tenants ();

			uint16_t old_tenants = bTenants;
			for (uint8_t id = 0U; id < 16U; id++)
			{
				if (((bTenants & (1U << id)) != 0U) &&
				    ((now_ms - tenant_last_seen[id]) >= 10000U))
				{
					bTenants &= (uint16_t)~(1U << id);
				}
			}

			if (bTenants != old_tenants)
			{
				updateLines ();
				if (nLine >= nMaxLines)
					nLine = MESSAGE_WELCOME;
				updateLCD (nLine);
			}
		}
		// =========================================
		
        DoorLock_Service (now_ms);

        // Poll 3x4 Keypad (edge-triggered on new keypress)
        uint8_t key = get_KeyPad_3x4_state();

        if ((key != 0xFFU) && (prev_key == 0xFFU))
            KeyPad_Key (key);

        prev_key = key;

        // Poll incoming Ethernet commands & audio
        Ethernet_Poll_Intercom (Tenant_Response);

        // Auto-reset scroll menu back to line 0 after 10 seconds
        if (menu_timer_active)
		{
			uint32_t elapsed = now_ms - menu_timer_ms;

			switch (state)
			{
				case CALL_STATE_SCANNING_UNITS:
					if (elapsed >= 3000U)
					{
						menu_timer_active = false;
						nLine = MESSAGE_WELCOME;
						state = CALL_STATE_UPDATE_LCD;
					}
					break;

				case CALL_STATE_OPEN_DOOR:
					if (elapsed >= 3000U)
					{
						menu_timer_active = false;
						state = CALL_STATE_CANCELLED;
					}
					break;

				case CALL_STATE_WAITING:
					if (elapsed >= 20000U)
					{
						menu_timer_active = false;
						state = CALL_STATE_CANCELLED;
					}
					break;

				case CALL_STATE_IDLE:
					if (elapsed >= 10000U)
					{
						menu_timer_active = false;
						nLine = MESSAGE_WELCOME;
						state = CALL_STATE_UPDATE_LCD;
					}
					break;

				case CALL_STATE_ANSWERED:
					if (elapsed >= 60000U)
					{
						menu_timer_active = false;
						state = CALL_STATE_CANCELLED;
					}
					break;
			}
		}

        // State Machine
        bool state_entered = (state != prev_state);
        prev_state = state;
        
        // =========================================
        
        switch (state)
		{
			case CALL_STATE_IDLE:
				break;
				
			case CALL_STATE_UPDATE_LCD:
				updateLCD (nLine);
				state = CALL_STATE_IDLE;
				break;

			case CALL_STATE_KEY_DOWN:
				nLine = (uint16_t)((nLine + 2U) % nMaxLines);
				updateLCD (nLine);
				menu_timer_ms = now_ms;
                menu_timer_active = true;
				state = CALL_STATE_UPDATE_LCD;
				break;
				
			case CALL_STATE_KEY_UP:
				nLine = (uint16_t)((nLine + nMaxLines - 2U) % nMaxLines);
				updateLCD (nLine);
				menu_timer_ms = now_ms;
                menu_timer_active = true;
				state = CALL_STATE_UPDATE_LCD;
				break;

			case CALL_STATE_CALL:
				nLine = MESSAGE_CALLING;
				updateLCD (nLine);
				Ethernet_Send_Command (CMD_CALL, (uint8_t)nBoardID, nCallTarget);
				Speaker_Start_Ring();
				state = CALL_STATE_WAITING;
				menu_timer_ms = now_ms;
                menu_timer_active = true;
				break;

			case CALL_STATE_WAITING:
				Speaker_Service_Ring (now_ms);
				break;
				
			case CALL_STATE_ANSWERED:
				if (state_entered)
                {
                    nLine = MESSAGE_ANSWERED;
					Speaker_Stop_Ring();
                    updateLCD (nLine);
                    menu_timer_ms = now_ms;
                    menu_timer_active = true;
                }
                
                // Half-duplex PTT: 
                // hold Blue Button (PC13) to talk; 
                // release to listen
                if (get_Button_state())
                {
                	speaker_streaming = false;
                	Green_On();
                    Red_Off();
                    audio_state = STATE_STREAMING_TX;
                    if (mic_live_block_ready)
                    {
                        mic_live_block_ready = false;
                        Ethernet_Send_Audio (recorded_track, ETHERNET_AUDIO_WORDS_PER_PKT, (uint8_t)nBoardID, nCallTarget);
                    }
                }
                else
                {
                    Green_Off();
                    audio_state = STATE_IDLE;
                    if (!speaker_streaming && (Speaker_LiveAvailWords() >= 512U))
                    {
                    	speaker_streaming = true;
                    	Speaker_StartLiveStream();
                    }

                    if (speaker_streaming && Speaker_ServiceLiveStream())
                    {
                    	speaker_streaming = false;
                        Red_Off();
                    }
                }
                break;
				
                // add a timer or a state with a timer to wait n seconds
				// for the person to get in.
			case CALL_STATE_OPEN_DOOR:
				if (state_entered)
                {
                    DoorLock_Open ();
                    updateLCD (MESSAGE_DOOR_UNLOCKED);
                    menu_timer_ms = now_ms;
                    menu_timer_active = true;

                    speaker_streaming = false;
                    audio_state = STATE_IDLE;
                    Speaker_Stop_Ring();
                    Speaker_Stop_Hardware ();
                }
                break;
				
			case CALL_STATE_CANCELLED:
				nLine = 0;
				DoorLock_Close();
				Green_Off();
				Red_Off();
				audio_state = STATE_IDLE;
				Speaker_Stop_Ring ();

				if (nCallTarget != BOARDID_NOTSET)
                {
                	Ethernet_Send_Command (CMD_CANCEL, (uint8_t)nBoardID, nCallTarget);
                    nCallTarget = BOARDID_NOTSET;
                }
                nLine = 0U;
				state = CALL_STATE_UPDATE_LCD;
				break;
			
			default:
				state = CALL_STATE_IDLE;
				break;
		}
	}
}
