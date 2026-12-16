#ifndef COOLEARTH_HW_H
#define COOLEARTH_HW_H

#include <stdbool.h>
#include "cfe.h"

bool   COOLEARTH_HW_Init(void);                 /* false: GPIO not available */
bool   COOLEARTH_HW_ReadTempC(float *TempC);    /* false: sensor read failed */
uint16 COOLEARTH_HW_ReadCpuMhz(void);           /* 0: unknown */
void   COOLEARTH_HW_SetLed(bool On);
bool   COOLEARTH_HW_SetLowPower(bool Low);      /* false: could not set it */

#endif
