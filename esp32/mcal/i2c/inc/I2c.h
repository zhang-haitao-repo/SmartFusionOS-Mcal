/**
 * @file I2c.h
 * @brief AUTOSAR I2C Driver (SWS_I2CDriver R24-11) - Channel/Job/Sequence model
 *
 * Note: I2C joined the AUTOSAR standard in R24-11 and its SWS is still DRAFT.
 * Terminology follows the new Controller/Target naming (formerly Master/Slave).
 */
#ifndef I2C_H
#define I2C_H

#include "Std_Types.h"

/* I2C hardware unit mode */
typedef enum {
    I2C_HW_UNIT_MODE_CONTROLLER = 0,
    I2C_HW_UNIT_MODE_TARGET
} I2c_HwUnitModeType;

/* Hardware unit status (SWS_I2CDriver) */
typedef enum {
    I2C_UNINIT = 0,
    I2C_IDLE,
    I2C_BUSY,
    I2C_TARGET_LISTENING
} I2c_StatusType;

/* Sequence result (SWS_I2CDriver) */
typedef enum {
    I2C_SEQ_OK = 0,
    I2C_SEQ_PENDING,
    I2C_SEQ_FAILED,
    I2C_SEQ_NACK
} I2c_SequenceResultType;

/* Channel: data buffer descriptor */
typedef struct {
    uint16_t  ChannelId;
    uint8_t  *DataBufferPtr;
    uint16_t  Length;
} I2c_ChannelType;

/* Job: one target address + one or more channels */
typedef struct {
    uint16_t          JobId;
    uint16_t          TargetAddress;   /* 7-bit address */
    const uint16_t   *ChannelList;
    uint8_t           NumChannels;
} I2c_JobType;

/* Sequence: ordered jobs */
typedef struct {
    uint16_t          SequenceId;
    const uint16_t   *JobList;
    uint8_t           NumJobs;
} I2c_SequenceType;

/* Hardware unit config */
typedef struct {
    uint8_t            HwUnit;
    I2c_HwUnitModeType Mode;
    uint32_t           SclSpeedHz;      /* e.g. 100000, 400000 */
} I2c_HwUnitConfigType;

typedef struct {
    const I2c_HwUnitConfigType *HwUnits;
    uint8_t                     NumHwUnits;
    const I2c_ChannelType      *Channels;
    uint8_t                     NumChannels;
    const I2c_JobType          *Jobs;
    uint8_t                     NumJobs;
    const I2c_SequenceType     *Sequences;
    uint8_t                     NumSequences;
    boolean                     DevErrorDetect;
} I2c_ConfigType;

/* API (SWS_I2CDriver chapter 8.3) */
void                  I2c_Init(const I2c_ConfigType *ConfigPtr);
void                  I2c_DeInit(void);
Std_ReturnType        I2c_SetupEB(uint16_t ChannelId, uint8_t *TxDataBufferPtr,
                                  uint8_t *RxDataBufferPtr, uint16_t Length);
Std_ReturnType        I2c_AsyncTransmit(uint16_t SequenceId);
Std_ReturnType        I2c_SyncTransmit(uint16_t SequenceId);
I2c_SequenceResultType I2c_GetResult(uint16_t SequenceId);
I2c_StatusType        I2c_GetStatus(uint8_t HwUnit);
Std_ReturnType        I2c_Cancel(uint16_t SequenceId);
void                  I2c_MainFunction(void);
void                  I2c_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* Callback (provided by upper layer via configuration in full AUTOSAR) */
extern void I2c_SeqEndNotification(uint16_t SequenceId, I2c_SequenceResultType Result);

/* DET / runtime error codes */
#define I2C_E_PARAM_CONFIG       0x0AU
#define I2C_E_PARAM_SEQUENCE     0x0BU
#define I2C_E_WRONG_CONDITION    0x0CU
#define I2C_E_WRONG_MODE         0x0DU
#define I2C_E_UNINIT             0x0EU

#endif /* I2C_H */
