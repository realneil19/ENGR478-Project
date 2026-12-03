#include <stdint.h>
#include <stdbool.h>
#include "stm32n657xx.h"
#include "HeartBeat.h"
#include "CallState.h"
#include "BoardID.h"
#include "LEDs.h"
#include "Button.h"
#include "KeyPad_1x4.h"
#include "Speaker.h"
#include "Microphone.h"
#include "Ethernet.h"
#include "Commands.h"
#include "Tenant.h"

#include "Tests.h"

// =====================================================================
static int nBoardID = BOARDID_NOTSET;

static int nTest = 0;
/*
 * 1 .. keypad 1x4 test
 * 2 .. doorlock test
 */

// =====================================================================

static volatile CallState state          = CALL_STATE_IDLE;
static volatile uint8_t   caller_id      = BOARDID_FRONT_DOOR;

// =====================================================================

void Tenant_Init (int nID)
{
	nBoardID = nID;
    KeyPad_1x4_Init ();
    if (nTest == 1) KeyPad_1x4_Test ();

    state = CALL_STATE_IDLE;
}

static void Building_Message (const Ethernet_Frame_t *response)
{
    // Ignore frames meant for a different board (unless broadcast 0xFF)
    if ((response->dst_ID != (uint8_t)nBoardID) && (response->dst_ID != 0xFFU))
        return;

    switch ((IntercomCMDs)response->cmd)
    {
        case CMD_IDENT:
            Ethernet_Send_Command (CMD_HERE, (uint8_t)nBoardID, response->src_ID);
            break;

        case CMD_CALL:
            if (state == CALL_STATE_IDLE)
            {
                caller_id = response->src_ID;
                state = CALL_STATE_CALL;
            }
            break;

        case CMD_AUDIO:
            if (state == CALL_STATE_ANSWERED)
            {
                Red_On();
                Speaker_LivePushWords (response->samples, response->word_count);
            }
            break;

        case CMD_CANCEL:
            if (state != CALL_STATE_IDLE)
            {
                state = CALL_STATE_CANCELLED;
            }
            break;

        default:
            break;
    }
}

static void Tenant_KeyPad_Key (uint8_t key)
{
    switch (key)
    {
        case '4': /* PD05: Pick Up / Answer Call */
            if (state == CALL_STATE_CALL)
            {
                Ethernet_Send_Command (CMD_ANSWER, (uint8_t)nBoardID, caller_id);
                state = CALL_STATE_ANSWERED;
            }
            break;

        case '3': /* PE10: Cancel / Hang Up */
            if ((state == CALL_STATE_CALL) || (state == CALL_STATE_ANSWERED))
            {
                Ethernet_Send_Command (CMD_CANCEL, (uint8_t)nBoardID, caller_id);
                state = CALL_STATE_CANCELLED;
            }
            break;

        case '1': /* PE00: Unlock Door & End Call */
            if ((state == CALL_STATE_CALL) || (state == CALL_STATE_ANSWERED))
            {
                Ethernet_Send_Command (CMD_OPEN, (uint8_t)nBoardID, caller_id);
                state = CALL_STATE_CANCELLED;
            }
            break;

        default:
            break;
    }
}

void Tenant_Run (void)
{
    uint8_t   prev_key   = 0xFFU;
    CallState prev_state = CALL_STATE_CANCELLED;

    bool speaker_streaming = false;

    while (true)
    {
    	uint32_t now_ms = Heartbeat_GetTickMs();

    	// =========================================
		// determine if the link went down

		Ethernet_MonitorLink (now_ms);

        // Poll 1x4 Keypad (edge-triggered on new keypress)
        uint8_t key = get_KeyPad_1x4_state();
        if ((key != 0xFFU) && (prev_key == 0xFFU))
            Tenant_KeyPad_Key (key);

        prev_key = key;

        // Poll incoming Ethernet commands & audio
        Ethernet_Poll_Intercom (Building_Message);

        // State Machine
        bool state_entered = (state != prev_state);
        prev_state = state;

        switch (state)
        {
            case CALL_STATE_IDLE:
                break;

            case CALL_STATE_CALL:
                if (state_entered)
                {
                    Red_On();
                    Speaker_Start_Ring ();
                }
                Speaker_Service_Ring (now_ms);
                break;

            case CALL_STATE_ANSWERED:
                if (state_entered)
                {
                    Speaker_Stop_Ring ();
                    Red_Off();
                }

                // Half-duplex PTT: hold Blue Button (PC13) to talk; release to listen
                if (get_Button_state ())
                {
                	speaker_streaming = false;
                	Green_On();
                    Red_Off();
                    audio_state = STATE_STREAMING_TX;

                    if (mic_live_block_ready)
                    {
                        mic_live_block_ready = false;
                        Ethernet_Send_Audio(recorded_track, ETHERNET_AUDIO_WORDS_PER_PKT,
                                            (uint8_t)nBoardID, caller_id);
                    }
                }
                else
                {
                    Green_Off();
                    audio_state = STATE_IDLE;
                    if ((!speaker_streaming) && (Speaker_LiveAvailWords() >= 512U))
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

            case CALL_STATE_CANCELLED:
                Speaker_Stop_Ring();
                Green_Off();
                Red_Off();
                audio_state = STATE_IDLE;
                state = CALL_STATE_IDLE;
                break;

            default:
                state = CALL_STATE_IDLE;
                break;
        }
    }
}
