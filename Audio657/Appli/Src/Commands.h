#pragma once

// ask the tenant if it's present
#define szCMD_IDENT   "__ IDENT  "
// response from the tenant IDENT
#define szCMD_HERE    "__ HERE   "
// sending audio
#define szCMD_AUDIO   "__ AUDIO  "
// ring a chime
#define szCMD_CALL    "__ CALL   "
// answer the call
#define szCMD_ANSWER  "__ ANSWER "
// open the door
#define szCMD_OPEN    "__ OPEN   "
// end the call
#define szCMD_CANCEL  "__ CANCEL "


typedef enum
{
	CMD_NONE	= 0U,
	CMD_IDENT   = 1U,
	CMD_HERE    = 2U,
	CMD_AUDIO   = 3U,
	CMD_CALL    = 4U,
	CMD_ANSWER  = 5U,
	CMD_OPEN    = 6U,
	CMD_CANCEL  = 7U
} IntercomCMDs;

