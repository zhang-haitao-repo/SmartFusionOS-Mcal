/**
 * @file Can.h
 * @brief AUTOSAR Can Driver (SWS_CANDriver) - ESP32 TWAI backend
 */
#ifndef CAN_H
#define CAN_H

#include "Std_Types.h"

typedef uint8_t  Can_ControllerIdType;
typedef uint16_t Can_HwHandleType;    /* HTH/HRH */
typedef uint32_t Can_IdType;

/* CAN frame (AUTOSAR Can_PduType style) */
typedef struct {
    Can_IdType   id;
    uint8_t      length;
    const uint8_t *sdu;
    Can_HwHandleType hth;
} Can_PduType;

/* Hardware object config (mailbox / filter) */
typedef struct {
    Can_IdType  CanId;
    uint8_t     CanMask;
    boolean     ExtendedId;
    uint8_t     HwObjectType;   /* 0=transmit, 1=receive */
} Can_HwObjectConfigType;

typedef struct {
    Can_ControllerIdType        ControllerId;
    uint32_t                    BaudRate;
    uint8_t                     TxPin;
    uint8_t                     RxPin;
    const Can_HwObjectConfigType *HwObjects;
    uint8_t                      NumHwObjects;
} Can_ControllerConfigType;

typedef struct {
    const Can_ControllerConfigType *Controllers;
    uint8_t                         NumControllers;
    boolean                         DevErrorDetect;
} Can_ConfigType;

/* API (SWS_CANDriver chapter 8.3) */
void           Can_Init(const Can_ConfigType *ConfigPtr);
void           Can_DeInit(void);
Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType *PduInfo);
void           Can_MainFunction_Read(void);
void           Can_MainFunction_Write(void);
void           Can_MainFunction_BusOff(void);
void           Can_MainFunction_Wakeup(void);
void           Can_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* Callbacks provided by upper layer (CanIf) */
extern void Can_RxIndication(Can_HwHandleType Hrh, Can_IdType CanId,
                             uint8_t CanDlc, const uint8_t *CanSduPtr);
extern void Can_TxConfirmation(Can_HwHandleType Hth);

/* DET error codes */
#define CAN_E_PARAM_POINTER    0x01U
#define CAN_E_PARAM_HANDLE     0x02U
#define CAN_E_PARAM_DLC        0x03U
#define CAN_E_PARAM_CONTROLLER 0x04U
#define CAN_E_UNINIT           0x05U
#define CAN_E_TRANSITION       0x06U

#endif /* CAN_H */
