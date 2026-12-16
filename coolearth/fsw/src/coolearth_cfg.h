#ifndef COOLEARTH_CFG_H
#define COOLEARTH_CFG_H

/* ---- Numbers you may want to change ---- */
#define COOLEARTH_TEMP_LIMIT_C    40.0f  /* SAFE above this [deg C] */
#define COOLEARTH_TLM_TICKS       15     /* NOMINAL telemetry: 15 x 4 s = 60 s */
#define COOLEARTH_LED_PIN         17     /* BCM number: GPIO17 = physical pin 11 */
                                         /* (gpio_demo already uses GPIO18)     */

/* ---- Linux files the app reads and writes ---- */
#define COOLEARTH_TEMP_FILE  "/sys/class/thermal/thermal_zone0/temp"
#define COOLEARTH_GOV_FILE   "/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"
#define COOLEARTH_FREQ_FILE  "/sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq"
#define COOLEARTH_GOV_NOMINAL "ondemand"   /* clock follows the load     */
#define COOLEARTH_GOV_SAFE    "powersave"  /* clock locked at its lowest */

#endif
