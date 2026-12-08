/**
 * @file Can.c
 * @brief AUTOSAR Can Driver implementation on ESP-IDF TWAI (CAN 2.0).
 */
#include "Can.h"
#include "Det.h"
#include "esp_log.h"
#include "driver/twai.h"

#define CAN_INSTANCE_ID 0U

static const Can_ConfigType *Can_ConfigPtr = NULL;
static boolean Can_Initialized = FALSE;

static const Can_ControllerConfigType *Can_FindController(uint8_t id)
{
    if (!Can_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < Can_ConfigPtr->NumControllers; ++i)
        if (Can_ConfigPtr->Controllers[i].ControllerId == id) return &Can_ConfigPtr->Controllers[i];
    return NULL;
}

void Can_Init(const Can_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->Controllers == NULL || ConfigPtr->NumControllers == 0) {
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x00U, CAN_E_PARAM_POINTER);
        return;
    }
    Can_ConfigPtr = ConfigPtr;
    const Can_ControllerConfigType *c = &ConfigPtr->Controllers[0];

    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)c->TxPin, (gpio_num_t)c->RxPin, TWAI_MODE_NORMAL);
    twai_timing_config_t t_config;
    switch (c->BaudRate) {
        case 500000: t_config = TWAI_TIMING_CONFIG_500KBITS();   break;
        case 250000: t_config = TWAI_TIMING_CONFIG_250KBITS();   break;
        case 125000: t_config = TWAI_TIMING_CONFIG_125KBITS();   break;
        default:     t_config = TWAI_TIMING_CONFIG_500KBITS();   break;
    }
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x00U, CAN_E_TRANSITION);
        return;
    }
    if (twai_start() != ESP_OK) {
        twai_driver_uninstall();
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x00U, CAN_E_TRANSITION);
        return;
    }
    Can_Initialized = TRUE;
}

void Can_DeInit(void)
{
    if (!Can_Initialized) return;
    twai_stop();
    twai_driver_uninstall();
    Can_Initialized = FALSE;
    Can_ConfigPtr = NULL;
}

Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType *PduInfo)
{
    if (!Can_Initialized) {
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x01U, CAN_E_UNINIT);
        return E_NOT_OK;
    }
    if (PduInfo == NULL || PduInfo->sdu == NULL) {
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x01U, CAN_E_PARAM_POINTER);
        return E_NOT_OK;
    }
    if (PduInfo->length > 8) {
        Det_ReportError(CAN_MODULE_ID, CAN_INSTANCE_ID, 0x01U, CAN_E_PARAM_DLC);
        return E_NOT_OK;
    }
    twai_message_t msg = { 0 };
    msg.identifier = PduInfo->id;
    msg.data_length_code = PduInfo->length;
    for (uint8_t i = 0; i < PduInfo->length; ++i) msg.data[i] = PduInfo->sdu[i];
    if (twai_transmit(&msg, pdMS_TO_TICKS(100)) != ESP_OK) return E_NOT_OK;
    if (Can_TxConfirmation) Can_TxConfirmation(Hth);
    return E_OK;
}

void Can_MainFunction_Read(void)
{
    if (!Can_Initialized) return;
    twai_message_t msg;
    while (twai_receive(&msg, 0) == ESP_OK) {
        if (Can_RxIndication)
            Can_RxIndication(0, msg.identifier, msg.data_length_code, msg.data);
    }
}

void Can_MainFunction_Write(void) { /* transmit is synchronous in Can_Write */ }
void Can_MainFunction_BusOff(void) { /* TWAI handles bus-off recovery internally */ }
void Can_MainFunction_Wakeup(void) { }

void Can_GetVersionInfo(Std_VersionInfoType *v)
{
    if (!v) return;
    v->vendorID = 0U;
    v->moduleID = CAN_MODULE_ID;
    v->sw_major_version = 1U;
    v->sw_minor_version = 0U;
    v->sw_patch_version = 0U;
}
