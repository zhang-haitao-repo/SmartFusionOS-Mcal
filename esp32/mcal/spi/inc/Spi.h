/**
 * @file Spi.h
 * @brief AUTOSAR SPI Handler/Driver (SWS_SPIHandlerDriver)
 *
 * Supports master mode only, full-duplex only (SWS_Spi_00040 / 00050).
 * Data model: Channel -> Job -> Sequence, with IB (internal buffer) and
 * EB (external buffer) channels.
 */
#ifndef SPI_H
#define SPI_H

#include "Std_Types.h"

typedef enum { SPI_IB = 0, SPI_EB = 1 } Spi_BufferType;
typedef enum { SPI_IDLE = 0, SPI_BUSY, SPI_COMPLETED, SPI_FAILED } Spi_StatusType;
typedef enum { SPI_JOB_OK = 0, SPI_JOB_PENDING, SPI_JOB_FAILED, SPI_JOB_QUEUED, SPI_JOB_CANCELED } Spi_JobResultType;
typedef enum { SPI_SEQ_OK = 0, SPI_SEQ_PENDING, SPI_SEQ_FAILED, SPI_SEQ_CANCELED } Spi_SeqResultType;
typedef enum { SPI_POLLING = 0, SPI_INTERRUPT } Spi_AsyncModeType;

typedef uint16_t Spi_ChannelType;
typedef uint16_t Spi_JobType;
typedef uint16_t Spi_SequenceType;

typedef struct {
    Spi_ChannelType  ChannelId;
    Spi_BufferType   BufferType;
    uint16_t         Length;
    uint8_t         *IB_Buffer;     /* for IB channels */
} Spi_ChannelConfigType;

typedef struct {
    Spi_JobType      JobId;
    uint8_t          HwUnit;        /* ESP32 SPI host: 1=HSPI, 2=VSPI */
    uint8_t          CsPin;         /* GPIO used as chip select */
    uint32_t         SpeedHz;
    uint8_t          DataWidth;     /* bits, typically 8 */
    const Spi_ChannelType *ChannelList;
    uint8_t          NumChannels;
} Spi_JobConfigType;

typedef struct {
    Spi_SequenceType SequenceId;
    const Spi_JobType *JobList;
    uint8_t           NumJobs;
} Spi_SequenceConfigType;

typedef struct {
    const Spi_ChannelConfigType   *Channels;
    uint8_t                        NumChannels;
    const Spi_JobConfigType       *Jobs;
    uint8_t                        NumJobs;
    const Spi_SequenceConfigType  *Sequences;
    uint8_t                        NumSequences;
    boolean                        DevErrorDetect;
} Spi_ConfigType;

/* API (SWS_SPIHandlerDriver chapter 8.3) */
void              Spi_Init(const Spi_ConfigType *ConfigPtr);
void              Spi_DeInit(void);
Std_ReturnType    Spi_WriteIB(Spi_ChannelType Channel, const uint8_t *DataBufferPtr);
Std_ReturnType    Spi_ReadIB(Spi_ChannelType Channel, uint8_t *DataBufferPtr);
Std_ReturnType    Spi_SetupEB(Spi_ChannelType Channel, const uint8_t *SrcDataBufferPtr,
                              uint8_t *DesDataBufferPtr, uint16_t Length);
Std_ReturnType    Spi_SyncTransmit(Spi_SequenceType Sequence);
Std_ReturnType    Spi_AsyncTransmit(Spi_SequenceType Sequence);
Spi_StatusType    Spi_GetStatus(void);
Spi_JobResultType Spi_GetJobResult(Spi_JobType Job);
Spi_SeqResultType Spi_GetSequenceResult(Spi_SequenceType Sequence);
Std_ReturnType    Spi_Cancel(Spi_SequenceType Sequence);
void              Spi_SetAsyncMode(Spi_AsyncModeType Mode);
void              Spi_MainFunction_Handling(void);
void              Spi_MainFunction_Driving(void);
void              Spi_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* Callbacks (weak, overridable by upper layer) */
extern void Spi_SeqEndNotification(Spi_SequenceType Sequence);
extern void Spi_JobEndNotification(Spi_JobType Job);

/* DET error codes */
#define SPI_E_PARAM_CHANNEL  0x0AU
#define SPI_E_PARAM_JOB      0x0BU
#define SPI_E_PARAM_SEQ      0x0CU
#define SPI_E_PARAM_LENGTH   0x0DU
#define SPI_E_UNINIT         0x0FU

#endif /* SPI_H */
