/* CoolEarth main application: state machine and command/telemetry handling. */
#include "coolearth_app.h"
#include "coolearth_cfg.h"
#include "coolearth_hw.h"
#include "coolearth_msgids.h"

static struct
{
    CFE_SB_PipeId_t   Pipe;
    COOLEARTH_HkPkt_t Hk;          /* also holds the state: mode, temp, counters */
    uint16            TickCounter;
} App;

static void SendHk(void)
{
    App.Hk.CpuMhz = COOLEARTH_HW_ReadCpuMhz();
    App.TickCounter = 0;
    CFE_SB_TimeStampMsg(&App.Hk.TlmHeader.Msg);
    CFE_SB_TransmitMsg(&App.Hk.TlmHeader.Msg, true);
}

/* The only place the mode changes, so the outputs always match it */
static void EnterMode(uint8 Mode)
{
    bool Safe = (Mode == COOLEARTH_MODE_SAFE);

    App.Hk.Mode = Mode;
    COOLEARTH_HW_SetLed(Safe);
    if (!COOLEARTH_HW_SetLowPower(Safe))
    {
        CFE_EVS_SendEvent(COOLEARTH_HW_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: could not change CPU governor");
    }
}

static void SampleTemperature(void)
{
    float TempC;

    if (COOLEARTH_HW_ReadTempC(&TempC))
    {
        App.Hk.TemperatureC = TempC;
        App.Hk.TempValid = 1;
    }
    else
    {
        App.Hk.TempValid = 0;
        CFE_EVS_SendEvent(COOLEARTH_HW_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: temperature read failed");
    }
}

/* Runs on every KIT_SCH tick (4 s) */
static void Tick(void)
{
    SampleTemperature();

    if (App.Hk.TempValid && App.Hk.TemperatureC > COOLEARTH_TEMP_LIMIT_C &&
        App.Hk.Mode != COOLEARTH_MODE_SAFE)
    {
        App.Hk.SafeEntryCount++;
        EnterMode(COOLEARTH_MODE_SAFE);
        CFE_EVS_SendEvent(COOLEARTH_MODE_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: Temp %.1f C > %.1f C, entering SAFE",
                          (double)App.Hk.TemperatureC, (double)COOLEARTH_TEMP_LIMIT_C);
    }

    App.TickCounter++;
    if (App.Hk.Mode == COOLEARTH_MODE_SAFE || App.TickCounter >= COOLEARTH_TLM_TICKS)
    {
        SendHk();
    }
}

static void SetNominal(void)
{
    SampleTemperature();   /* decide on a fresh reading */

    if (!App.Hk.TempValid || App.Hk.TemperatureC > COOLEARTH_TEMP_LIMIT_C)
    {
        App.Hk.ErrCounter++;
        CFE_EVS_SendEvent(COOLEARTH_REJECT_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: SET_NOMINAL rejected, Temp %.1f C (limit %.1f C, valid=%d)",
                          (double)App.Hk.TemperatureC, (double)COOLEARTH_TEMP_LIMIT_C,
                          App.Hk.TempValid);
        return;
    }
    App.Hk.CmdCounter++;
    EnterMode(COOLEARTH_MODE_NOMINAL);
    CFE_EVS_SendEvent(COOLEARTH_MODE_EID, CFE_EVS_EventType_INFORMATION,
                      "COOLEARTH: back to NOMINAL, Temp %.1f C", (double)App.Hk.TemperatureC);
    SendHk();
}

static void GroundCommand(const CFE_SB_Buffer_t *Buf)
{
    CFE_MSG_FcnCode_t Code = 0;
    CFE_MSG_Size_t    Size = 0;

    CFE_MSG_GetFcnCode(&Buf->Msg, &Code);
    CFE_MSG_GetSize(&Buf->Msg, &Size);

    /* None of the commands has arguments */
    if (Size != sizeof(CFE_MSG_CommandHeader_t))
    {
        App.Hk.ErrCounter++;
        CFE_EVS_SendEvent(COOLEARTH_BADMSG_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: bad command length %u, CC %u",
                          (unsigned int)Size, (unsigned int)Code);
        return;
    }

    switch (Code)
    {
        case COOLEARTH_NOOP_CC:
            App.Hk.CmdCounter++;
            CFE_EVS_SendEvent(COOLEARTH_CMD_EID, CFE_EVS_EventType_INFORMATION,
                              "COOLEARTH: No-op command");
            break;

        case COOLEARTH_RESET_CC:
            App.Hk.CmdCounter = 0;
            App.Hk.ErrCounter = 0;
            CFE_EVS_SendEvent(COOLEARTH_CMD_EID, CFE_EVS_EventType_INFORMATION,
                              "COOLEARTH: Reset counters");
            break;

        case COOLEARTH_SET_NOMINAL_CC:
            SetNominal();
            break;

        case COOLEARTH_SET_SAFE_CC:
            App.Hk.CmdCounter++;
            EnterMode(COOLEARTH_MODE_SAFE);
            CFE_EVS_SendEvent(COOLEARTH_MODE_EID, CFE_EVS_EventType_INFORMATION,
                              "COOLEARTH: SAFE by ground command");
            SendHk();
            break;

        default:
            App.Hk.ErrCounter++;
            CFE_EVS_SendEvent(COOLEARTH_BADMSG_EID, CFE_EVS_EventType_ERROR,
                              "COOLEARTH: unknown command code %u", (unsigned int)Code);
            break;
    }
}

static int32 Init(void)
{
    int32 Status;

    Status = CFE_EVS_Register(NULL, 0, CFE_EVS_EventFilter_BINARY);
    if (Status != CFE_SUCCESS) return Status;

    CFE_MSG_Init(&App.Hk.TlmHeader.Msg, CFE_SB_ValueToMsgId(COOLEARTH_HK_TLM_MID),
                 sizeof(App.Hk));

    Status = CFE_SB_CreatePipe(&App.Pipe, 12, "COOLEARTH_PIPE");
    if (Status != CFE_SUCCESS) return Status;
    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(COOLEARTH_CMD_MID), App.Pipe);
    if (Status != CFE_SUCCESS) return Status;
    Status = CFE_SB_Subscribe(CFE_SB_ValueToMsgId(COOLEARTH_SEND_HK_MID), App.Pipe);
    if (Status != CFE_SUCCESS) return Status;

    if (!COOLEARTH_HW_Init())
    {
        CFE_EVS_SendEvent(COOLEARTH_HW_EID, CFE_EVS_EventType_ERROR,
                          "COOLEARTH: GPIO map failed, LED disabled");
    }
    EnterMode(COOLEARTH_MODE_NOMINAL);   /* known state, even after a crash in SAFE */
    SampleTemperature();
    App.TickCounter = COOLEARTH_TLM_TICKS - 1;   /* first telemetry on first tick */

    CFE_EVS_SendEvent(COOLEARTH_INIT_EID, CFE_EVS_EventType_INFORMATION,
                      "COOLEARTH: initialized, Temp %.1f C, limit %.1f C",
                      (double)App.Hk.TemperatureC, (double)COOLEARTH_TEMP_LIMIT_C);
    return CFE_SUCCESS;
}

void COOLEARTH_AppMain(void)
{
    uint32           RunStatus = CFE_ES_RunStatus_APP_RUN;
    CFE_SB_Buffer_t *Buf;
    CFE_SB_MsgId_t   MsgId;

    if (Init() != CFE_SUCCESS)
    {
        RunStatus = CFE_ES_RunStatus_APP_ERROR;
    }

    while (CFE_ES_RunLoop(&RunStatus))
    {
        if (CFE_SB_ReceiveBuffer(&Buf, App.Pipe, CFE_SB_PEND_FOREVER) != CFE_SUCCESS)
        {
            CFE_ES_WriteToSysLog("COOLEARTH: pipe read error\n");
            RunStatus = CFE_ES_RunStatus_APP_ERROR;
            continue;
        }

        MsgId = CFE_SB_INVALID_MSG_ID;
        CFE_MSG_GetMsgId(&Buf->Msg, &MsgId);

        switch (CFE_SB_MsgIdToValue(MsgId))
        {
            case COOLEARTH_SEND_HK_MID: Tick();             break;
            case COOLEARTH_CMD_MID:     GroundCommand(Buf); break;
            default:                                        break;
        }
    }

    COOLEARTH_HW_SetLed(false);
    COOLEARTH_HW_SetLowPower(false);
    CFE_ES_ExitApp(RunStatus);
}
