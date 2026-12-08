/**
 * @file Dio.h
 * @brief AUTOSAR Dio Driver - digital I/O access (SWS_DIODriver)
 *
 * Dio works on pins/ports configured by the Port driver. Read/write is
 * synchronous and unbuffered.
 */
#ifndef DIO_H
#define DIO_H

#include "Std_Types.h"
#include "Port.h"

typedef uint16_t Dio_ChannelType;
typedef uint8_t  Dio_PortType;
typedef uint8_t  Dio_LevelType;   /* STD_HIGH / STD_LOW */
typedef uint16_t Dio_PortLevelType;

/* A channel group: adjacent bits within one hardware port */
typedef struct {
    Dio_PortType     Port;
    Dio_ChannelType  Offset;   /* LSB position of the group */
    uint8_t          Mask;     /* width bits mask */
} Dio_ChannelGroupType;

/* Dio configuration (references pins configured by Port) */
typedef struct {
    const Dio_ChannelType *Channels;
    uint16_t               NumChannels;
} Dio_ConfigType;

/* API (SWS_DIODriver chapter 8.3) */
void              Dio_Init(const Dio_ConfigType *ConfigPtr);
Dio_LevelType     Dio_ReadChannel(Dio_ChannelType ChannelId);
void              Dio_WriteChannel(Dio_ChannelType ChannelId, Dio_LevelType Level);
Dio_PortLevelType Dio_ReadPort(Dio_PortType PortId);
void              Dio_WritePort(Dio_PortType PortId, Dio_PortLevelType Level);
Dio_PortLevelType Dio_ReadChannelGroup(const Dio_ChannelGroupType *ChannelGroupIdPtr);
void              Dio_WriteChannelGroup(const Dio_ChannelGroupType *ChannelGroupIdPtr,
                                        Dio_PortLevelType Level);
Dio_LevelType     Dio_FlipChannel(Dio_ChannelType ChannelId);
void              Dio_MaskedWritePort(Dio_PortType PortId, Dio_PortLevelType Level,
                                      Dio_PortLevelType Mask);
void              Dio_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* DET error codes (SWS_DIODriver) */
#define DIO_E_PARAM_INVALID_CHANNEL_ID  0x0AU
#define DIO_E_PARAM_INVALID_PORT_ID     0x14U
#define DIO_E_PARAM_INVALID_GROUP       0x1FU
#define DIO_E_PARAM_POINTER             0x20U
#define DIO_E_UNINIT                    0x21U

#endif /* DIO_H */
