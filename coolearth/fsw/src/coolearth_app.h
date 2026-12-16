#ifndef COOLEARTH_APP_H
#define COOLEARTH_APP_H

#include <stdbool.h>
#include "cfe.h"

/* Modes. Future ones (DEPLOYMENT, SLEW, ...) get the next numbers. */
#define COOLEARTH_MODE_NOMINAL  0
#define COOLEARTH_MODE_SAFE     1

/* Command codes */
#define COOLEARTH_NOOP_CC         0
#define COOLEARTH_RESET_CC        1
#define COOLEARTH_SET_NOMINAL_CC  2
#define COOLEARTH_SET_SAFE_CC     3

/* Event IDs */
#define COOLEARTH_INIT_EID    1
#define COOLEARTH_CMD_EID     2
#define COOLEARTH_MODE_EID    3
#define COOLEARTH_REJECT_EID  4
#define COOLEARTH_HW_EID      5
#define COOLEARTH_BADMSG_EID  6

/* Field order here = item order in coolearth_tlm.txt */
typedef struct
{
    CFE_MSG_TelemetryHeader_t TlmHeader;
    uint8  CmdCounter;
    uint8  ErrCounter;
    uint8  Mode;
    uint8  SafeEntryCount;
    float  TemperatureC;
    uint16 CpuMhz;
    uint8  TempValid;
    uint8  Spare;
} COOLEARTH_HkPkt_t;

void COOLEARTH_AppMain(void);

#endif
