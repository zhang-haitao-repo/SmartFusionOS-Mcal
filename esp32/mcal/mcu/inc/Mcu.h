/**
 * @file Mcu.h
 * @brief AUTOSAR Mcu Driver - clock and reset control (SWS_MCUDriver)
 */
#ifndef MCU_H
#define MCU_H

#include "Std_Types.h"

typedef uint8_t Mcu_ClockType;
typedef uint8_t Mcu_ModeType;

/* PLL status (SWS_MCUDriver) */
typedef enum {
    MCU_PLL_UNINIT = 0,
    MCU_PLL_LOCKED,
    MCU_PLL_UNLOCKED
} Mcu_PllStatusType;

/* Power mode (SWS_MCUDriver) */
typedef enum {
    MCU_MODE_NORMAL = 0,
    MCU_MODE_SLEEP,
    MCU_MODE_DEEP_SLEEP
} Mcu_PowerModeType;

/* Reset reason type (subset for ESP32) */
typedef enum {
    MCU_RESET_UNDEFINED = 0,
    MCU_RESET_POWER_ON,
    MCU_RESET_EXTERNAL,
    MCU_RESET_WATCHDOG,
    MCU_RESET_SOFTWARE,
    MCU_RESET_BROWN_OUT
} Mcu_ResetType;

/* Clock configuration (ESP32 main CPU frequency in MHz) */
typedef struct {
    uint32_t CpuClockMHz;   /* e.g. 80, 160, 240 */
} Mcu_ClockConfigType;

typedef struct {
    const Mcu_ClockConfigType *ClockConfig;
    uint8_t                    NumClockConfigs;
    Mcu_ClockType              DefaultClock;
    Mcu_ModeType               DefaultMode;
} Mcu_ConfigType;

/* API (SWS_MCUDriver chapter 8.3) */
void          Mcu_Init(const Mcu_ConfigType *ConfigPtr);
void          Mcu_DeInit(void);
Std_ReturnType Mcu_InitClock(Mcu_ClockType ClockSetting);
void          Mcu_DistributePllClock(void);
Mcu_PllStatusType Mcu_GetPllStatus(void);
Std_ReturnType Mcu_PerformReset(void);
Mcu_ResetType Mcu_GetResetReason(void);
uint32_t      Mcu_GetResetRawValue(void);
Mcu_PowerModeType Mcu_SetMode(Mcu_ModeType McuMode);
void          Mcu_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* DET error codes */
#define MCU_E_PARAM_CONFIG   0x0AU
#define MCU_E_PARAM_CLOCK    0x0BU
#define MCU_E_PARAM_MODE     0x0CU
#define MCU_E_UNINIT         0x0FU
#define MCU_E_PLL_NOT_LOCKED 0x12U
#define MCU_E_PARAM_POINTER  0x13U

#endif /* MCU_H */
