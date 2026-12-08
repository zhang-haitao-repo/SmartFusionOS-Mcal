/**
 * @file Dio.c
 * @brief AUTOSAR Dio Driver implementation on ESP-IDF GPIO.
 *
 * Note: per SWS_Dio_00061, Dio has no port structure config/initialization -
 * pins are configured by Port_Init. This Init only records configuration.
 */
#include "Dio.h"
#include "Det.h"
#include "driver/gpio.h"

#define DIO_INSTANCE_ID 0U
#define DIO_API_READCHANNEL  0x00U
#define DIO_API_WRITECHANNEL 0x01U
#define DIO_API_READPORT     0x02U
#define DIO_API_WRITEPORT    0x03U
#define DIO_API_INIT         0x0FU

static const Dio_ConfigType *Dio_ConfigPtr = NULL;

void Dio_Init(const Dio_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->Channels == NULL) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, DIO_API_INIT, DIO_E_PARAM_POINTER);
        return;
    }
    Dio_ConfigPtr = ConfigPtr;
}

static boolean Dio_IsValidChannel(Dio_ChannelType ChannelId)
{
    if (Dio_ConfigPtr == NULL) return FALSE;
    for (uint16_t i = 0; i < Dio_ConfigPtr->NumChannels; ++i) {
        if (Dio_ConfigPtr->Channels[i] == ChannelId) return TRUE;
    }
    return FALSE;
}

Dio_LevelType Dio_ReadChannel(Dio_ChannelType ChannelId)
{
    if (!Dio_IsValidChannel(ChannelId)) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, DIO_API_READCHANNEL, DIO_E_PARAM_INVALID_CHANNEL_ID);
        return STD_LOW;
    }
    return (gpio_get_level((gpio_num_t)ChannelId) != 0) ? STD_HIGH : STD_LOW;
}

void Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level)
{
    if (!Dio_IsValidChannel(ChannelId)) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, DIO_API_WRITECHANNEL, DIO_E_PARAM_INVALID_CHANNEL_ID);
        return;
    }
    gpio_set_level((gpio_num_t)ChannelId, (Level == STD_HIGH) ? 1 : 0);
}

Dio_PortLevelType Dio_ReadPort(Dio_PortType PortId)
{
    /* ESP32 has no hardware GPIO port registers like classic MCUs;
     * treat PortId as base pin and read 16 consecutive pins as a bitmap. */
    Dio_PortLevelType level = 0;
    for (uint8_t bit = 0; bit < 16; ++bit) {
        gpio_num_t pin = (gpio_num_t)(PortId * 16U + bit);
        if (gpio_get_level(pin) != 0) level |= (1U << bit);
    }
    return level;
}

void Dio_WritePort(Dio_PortType PortId, Dio_PortLevelType Level)
{
    for (uint8_t bit = 0; bit < 16; ++bit) {
        gpio_num_t pin = (gpio_num_t)(PortId * 16U + bit);
        gpio_set_level(pin, (Level & (1U << bit)) ? 1 : 0);
    }
}

Dio_PortLevelType Dio_ReadChannelGroup(const Dio_ChannelGroupType *g)
{
    if (g == NULL) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, 0x04U, DIO_E_PARAM_POINTER);
        return 0;
    }
    Dio_PortLevelType port = Dio_ReadPort(g->Port);
    return (Dio_PortLevelType)((port >> g->Offset) & g->Mask);
}

void Dio_WriteChannelGroup(const Dio_ChannelGroupType *g, Dio_PortLevelType Level)
{
    if (g == NULL) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, 0x05U, DIO_E_PARAM_POINTER);
        return;
    }
    Dio_PortLevelType port = Dio_ReadPort(g->Port);
    port = (Dio_PortLevelType)((port & ~((Dio_PortLevelType)g->Mask << g->Offset)) |
                               ((Level & g->Mask) << g->Offset));
    Dio_WritePort(g->Port, port);
}

Dio_LevelType Dio_FlipChannel(Dio_ChannelType ChannelId)
{
    Dio_LevelType level = Dio_ReadChannel(ChannelId);
    Dio_WriteChannel(ChannelId, (level == STD_HIGH) ? STD_LOW : STD_HIGH);
    return (level == STD_HIGH) ? STD_LOW : STD_HIGH;
}

void Dio_MaskedWritePort(Dio_PortType PortId, Dio_PortLevelType Level, Dio_PortLevelType Mask)
{
    Dio_PortLevelType port = Dio_ReadPort(PortId);
    Dio_WritePort(PortId, (Dio_PortLevelType)((port & ~Mask) | (Level & Mask)));
}

void Dio_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr)
{
    if (VersionInfoPtr == NULL) {
        Det_ReportError(DIO_MODULE_ID, DIO_INSTANCE_ID, 0x07U, DIO_E_PARAM_POINTER);
        return;
    }
    VersionInfoPtr->vendorID = 0x0000U;
    VersionInfoPtr->moduleID = DIO_MODULE_ID;
    VersionInfoPtr->sw_major_version = 1U;
    VersionInfoPtr->sw_minor_version = 0U;
    VersionInfoPtr->sw_patch_version = 0U;
}
