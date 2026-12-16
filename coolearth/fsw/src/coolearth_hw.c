/* Everything that touches the Pi hardware. The state machine does not. */
#include <stdio.h>
#include "coolearth_hw.h"
#include "coolearth_cfg.h"
#include "gpio.h"

static bool GpioOk = false;

bool COOLEARTH_HW_Init(void)
{
    GpioOk = (gpio_map() >= 0);
    if (GpioOk)
    {
        gpio_out(COOLEARTH_LED_PIN);
    }
    return GpioOk;
}

static bool ReadLong(const char *Path, long *Value)
{
    bool  Ok;
    FILE *File = fopen(Path, "r");

    if (File == NULL) return false;
    Ok = (fscanf(File, "%ld", Value) == 1);
    fclose(File);
    return Ok;
}

bool COOLEARTH_HW_ReadTempC(float *TempC)
{
    long MilliC;

    if (!ReadLong(COOLEARTH_TEMP_FILE, &MilliC)) return false;
    *TempC = (float)MilliC / 1000.0f;
    return true;
}

uint16 COOLEARTH_HW_ReadCpuMhz(void)
{
    long KHz;

    if (!ReadLong(COOLEARTH_FREQ_FILE, &KHz)) return 0;
    return (uint16)(KHz / 1000);
}

void COOLEARTH_HW_SetLed(bool On)
{
    if (!GpioOk) return;
    if (On) gpio_set(COOLEARTH_LED_PIN);
    else    gpio_clr(COOLEARTH_LED_PIN);
}

bool COOLEARTH_HW_SetLowPower(bool Low)
{
    bool  Ok;
    FILE *File = fopen(COOLEARTH_GOV_FILE, "w");

    if (File == NULL) return false;
    Ok = (fputs(Low ? COOLEARTH_GOV_SAFE : COOLEARTH_GOV_NOMINAL, File) >= 0);
    if (fclose(File) != 0) Ok = false;   /* sysfs reports errors on close */
    return Ok;
}
