/**
 * @file Mcu.c
 * @brief AUTOSAR Mcu Driver implementation on ESP-IDF.
 *
 * Per SWS_Spi_00244-style constraint, clock/PLL setup belongs here, not in
 * peripheral drivers. ESP32 CPU frequency is set via esp_pm / rtc_clk.
 */
#include "Mcu.h"
#include "Det.h"
#include "esp_log.h"
#include "esp_system.h"
#include "driver/gpio.h"
#include "soc/rtc.h"

#define MCU_INSTANCE_ID 0U
#define MCU_API_INIT        0x00U
#define MCU_API_INITCLOCK   0x02U
#define MCU_API_PERFORMRESET 0x10U

static const Mcu_ConfigType *Mcu_ConfigPtr = NULL;
static Mcu_PllStatusType Mcu_PllStatus = MCU_PLL_UNINIT;

void Mcu_Init(const Mcu_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->ClockConfig == NULL) {
        Det_ReportError(MCU_MODULE_ID, MCU_INSTANCE_ID, MCU_API_INIT, MCU_E_PARAM_CONFIG);
        return;
    }
    Mcu_ConfigPtr = ConfigPtr;
}

void Mcu_DeInit(void)
{
    Mcu_ConfigPtr = NULL;
    Mcu_PllStatus = MCU_PLL_UNINIT;
}

Std_ReturnType Mcu_InitClock(Mcu_ClockType ClockSetting)
{
    if (Mcu_ConfigPtr == NULL) {
        Det_ReportError(MCU_MODULE_ID, MCU_INSTANCE_ID, MCU_API_INITCLOCK, MCU_E_UNINIT);
        return E_NOT_OK;
    }
    if (ClockSetting >= Mcu_ConfigPtr->NumClockConfigs) {
        Det_ReportError(MCU_MODULE_ID, MCU_INSTANCE_ID, MCU_API_INITCLOCK, MCU_E_PARAM_CLOCK);
        return E_NOT_OK;
    }
    uint32_t mhz = Mcu_ConfigPtr->ClockConfig[ClockSetting].CpuClockMHz;
    /* ESP32 supports 80/160/240 MHz; other values fall back to 240 */
    rtc_cpu_freq_t freq;
    switch (mhz) {
        case 80:  freq = RTC_CPU_FREQ_80M;  break;
        case 160: freq = RTC_CPU_FREQ_160M; break;
        case 240: freq = RTC_CPU_FREQ_240M; break;
        default:  freq = RTC_CPU_FREQ_240M; break;
    }
    rtc_clk_cpu_freq_set(freq);
    Mcu_PllStatus = MCU_PLL_LOCKED;
    return E_OK;
}

void Mcu_DistributePllClock(void)
{
    /* ESP32 clock is applied directly in Mcu_InitClock; no separate step. */
}

Mcu_PllStatusType Mcu_GetPllStatus(void)
{
    return Mcu_PllStatus;
}

Std_ReturnType Mcu_PerformReset(void)
{
    if (Mcu_ConfigPtr == NULL) {
        Det_ReportError(MCU_MODULE_ID, MCU_INSTANCE_ID, MCU_API_PERFORMRESET, MCU_E_UNINIT);
        return E_NOT_OK;
    }
    esp_restart();
    return E_OK;   /* never reached */
}

Mcu_ResetType Mcu_GetResetReason(void)
{
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON:   return MCU_RESET_POWER_ON;
        case ESP_RST_EXT:       return MCU_RESET_EXTERNAL;
        case ESP_RST_WDT:       return MCU_RESET_WATCHDOG;
        case ESP_RST_SW:        return MCU_RESET_SOFTWARE;
        case ESP_RST_BROWNOUT:  return MCU_RESET_BROWN_OUT;
        default:                return MCU_RESET_UNDEFINED;
    }
}

uint32_t Mcu_GetResetRawValue(void)
{
    return (uint32_t)esp_reset_reason();
}

Mcu_PowerModeType Mcu_SetMode(Mcu_ModeType McuMode)
{
    (void)McuMode;
    /* Actual sleep modes require esp_pm configuration; stub for now. */
    return MCU_MODE_NORMAL;
}

void Mcu_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr)
{
    if (VersionInfoPtr == NULL) {
        Det_ReportError(MCU_MODULE_ID, MCU_INSTANCE_ID, 0x11U, MCU_E_PARAM_POINTER);
        return;
    }
    VersionInfoPtr->vendorID = 0x0000U;
    VersionInfoPtr->moduleID = MCU_MODULE_ID;
    VersionInfoPtr->sw_major_version = 1U;
    VersionInfoPtr->sw_minor_version = 0U;
    VersionInfoPtr->sw_patch_version = 0U;
}
