/**
 * @file Det.c
 * @brief Lightweight Default Error Tracer implementation.
 */
#include "Det.h"
#include "esp_log.h"

static const char *TAG = "Det";

Std_ReturnType Det_ReportError(uint16_t ModuleId, uint8_t InstanceId,
                               uint8_t ApiId, uint8_t ErrorCode)
{
    ESP_LOGE(TAG, "DEV_ERROR module=0x%04X inst=%u api=%u err=%u",
             ModuleId, InstanceId, ApiId, ErrorCode);
    return E_OK;
}

Std_ReturnType Det_ReportRuntimeError(uint16_t ModuleId, uint8_t InstanceId,
                                      uint8_t ApiId, uint8_t ErrorCode)
{
    ESP_LOGE(TAG, "RUNTIME_ERROR module=0x%04X inst=%u api=%u err=%u",
             ModuleId, InstanceId, ApiId, ErrorCode);
    return E_OK;
}

Std_ReturnType Det_ReportTransientFault(uint16_t ModuleId, uint8_t InstanceId,
                                        uint8_t ApiId, uint8_t ErrorCode)
{
    ESP_LOGW(TAG, "TRANSIENT_FAULT module=0x%04X inst=%u api=%u err=%u",
             ModuleId, InstanceId, ApiId, ErrorCode);
    return E_OK;
}
