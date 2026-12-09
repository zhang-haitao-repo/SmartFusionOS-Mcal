/**
 * @file Spi.c
 * @brief AUTOSAR SPI Handler/Driver implementation on ESP-IDF SPI master.
 */
#include "Spi.h"
#include "Det.h"
#include "esp_log.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"

#define SPI_INSTANCE_ID 0U

static const Spi_ConfigType *Spi_ConfigPtr = NULL;
static spi_device_handle_t Spi_Devices[8] = { NULL };
static Spi_AsyncModeType Spi_AsyncMode = SPI_POLLING;
static Spi_SeqResultType Spi_SeqResults[16] = { SPI_SEQ_OK };
static Spi_JobResultType Spi_JobResults[16] = { SPI_JOB_OK };

static const Spi_ChannelConfigType *Spi_FindChannel(Spi_ChannelType id)
{
    if (!Spi_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < Spi_ConfigPtr->NumChannels; ++i)
        if (Spi_ConfigPtr->Channels[i].ChannelId == id) return &Spi_ConfigPtr->Channels[i];
    return NULL;
}
static const Spi_JobConfigType *Spi_FindJob(Spi_JobType id)
{
    if (!Spi_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < Spi_ConfigPtr->NumJobs; ++i)
        if (Spi_ConfigPtr->Jobs[i].JobId == id) return &Spi_ConfigPtr->Jobs[i];
    return NULL;
}
static const Spi_SequenceConfigType *Spi_FindSeq(Spi_SequenceType id)
{
    if (!Spi_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < Spi_ConfigPtr->NumSequences; ++i)
        if (Spi_ConfigPtr->Sequences[i].SequenceId == id) return &Spi_ConfigPtr->Sequences[i];
    return NULL;
}

void Spi_Init(const Spi_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->Jobs == NULL) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x00U, SPI_E_UNINIT);
        return;
    }
    Spi_ConfigPtr = ConfigPtr;
    /* Initialize one ESP-IDF SPI bus per distinct HwUnit used by jobs */
    for (uint8_t j = 0; j < ConfigPtr->NumJobs; ++j) {
        const Spi_JobConfigType *job = &ConfigPtr->Jobs[j];
        /* SPI2_HOST is available on all targets (VSPI on ESP32, SPI2 on S3/C3) */
        spi_host_device_t host = SPI2_HOST;
        spi_bus_config_t buscfg = {
            .mosi_io_num = 13, .miso_io_num = 12, .sclk_io_num = 14,
            .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 4096,
        };
        spi_bus_initialize(host, &buscfg, SPI_DMA_CH_AUTO);

        spi_device_interface_config_t devcfg = {
            .clock_speed_hz = job->SpeedHz,
            .mode = 0,
            .spics_io_num = job->CsPin,
            .queue_size = 7,
        };
        if (job->JobId < 8) {
            spi_bus_add_device(host, &devcfg, &Spi_Devices[job->JobId]);
        }
    }
}

void Spi_DeInit(void)
{
    for (uint8_t i = 0; i < 8; ++i) {
        if (Spi_Devices[i]) { spi_bus_remove_device(Spi_Devices[i]); Spi_Devices[i] = NULL; }
    }
    Spi_ConfigPtr = NULL;
}

Std_ReturnType Spi_WriteIB(Spi_ChannelType Channel, const uint8_t *DataBufferPtr)
{
    Spi_ChannelConfigType *ch = (Spi_ChannelConfigType *)Spi_FindChannel(Channel);
    if (!ch || !DataBufferPtr) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x01U, SPI_E_PARAM_CHANNEL);
        return E_NOT_OK;
    }
    for (uint16_t i = 0; i < ch->Length; ++i) ch->IB_Buffer[i] = DataBufferPtr[i];
    return E_OK;
}

Std_ReturnType Spi_ReadIB(Spi_ChannelType Channel, uint8_t *DataBufferPtr)
{
    Spi_ChannelConfigType *ch = (Spi_ChannelConfigType *)Spi_FindChannel(Channel);
    if (!ch || !DataBufferPtr) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x02U, SPI_E_PARAM_CHANNEL);
        return E_NOT_OK;
    }
    for (uint16_t i = 0; i < ch->Length; ++i) DataBufferPtr[i] = ch->IB_Buffer[i];
    return E_OK;
}

Std_ReturnType Spi_SetupEB(Spi_ChannelType Channel, const uint8_t *Src, uint8_t *Des, uint16_t Length)
{
    Spi_ChannelConfigType *ch = (Spi_ChannelConfigType *)Spi_FindChannel(Channel);
    if (!ch) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x03U, SPI_E_PARAM_CHANNEL);
        return E_NOT_OK;
    }
    if (Length > ch->Length) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x03U, SPI_E_PARAM_LENGTH);
        return E_NOT_OK;
    }
    ch->IB_Buffer = (uint8_t *)Src;   /* reuse pointer for EB in this simplified impl */
    (void)Des;
    return E_OK;
}

static Std_ReturnType Spi_TransmitJob(Spi_JobType id)
{
    const Spi_JobConfigType *job = Spi_FindJob(id);
    if (!job || job->JobId >= 8 || !Spi_Devices[job->JobId]) return E_NOT_OK;
    for (uint8_t c = 0; c < job->NumChannels; ++c) {
        const Spi_ChannelConfigType *ch = Spi_FindChannel(job->ChannelList[c]);
        if (!ch || !ch->IB_Buffer) continue;
        spi_transaction_t t = {
            .length = (size_t)ch->Length * 8,
            .tx_buffer = ch->IB_Buffer,
            .rx_buffer = NULL,
        };
        if (spi_device_transmit(Spi_Devices[job->JobId], &t) != ESP_OK) return E_NOT_OK;
    }
    return E_OK;
}

static Std_ReturnType Spi_DoTransmit(Spi_SequenceType Sequence)
{
    if (!Spi_ConfigPtr) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x04U, SPI_E_UNINIT);
        return E_NOT_OK;
    }
    const Spi_SequenceConfigType *seq = Spi_FindSeq(Sequence);
    if (!seq || Sequence >= 16) {
        Det_ReportError(SPI_MODULE_ID, SPI_INSTANCE_ID, 0x04U, SPI_E_PARAM_SEQ);
        return E_NOT_OK;
    }
    Spi_SeqResults[Sequence] = SPI_SEQ_PENDING;
    Std_ReturnType ret = E_OK;
    for (uint8_t j = 0; j < seq->NumJobs; ++j) {
        Spi_JobType jid = seq->JobList[j];
        Spi_JobResults[jid & 0x0F] = SPI_JOB_PENDING;
        if (Spi_TransmitJob(jid) != E_OK) {
            Spi_JobResults[jid & 0x0F] = SPI_JOB_FAILED;
            Spi_SeqResults[Sequence] = SPI_SEQ_FAILED;
            ret = E_NOT_OK;
            break;
        }
        Spi_JobResults[jid & 0x0F] = SPI_JOB_OK;
    }
    if (ret == E_OK) Spi_SeqResults[Sequence] = SPI_SEQ_OK;
    if (Spi_SeqEndNotification) Spi_SeqEndNotification(Sequence);
    return ret;
}

Std_ReturnType Spi_SyncTransmit(Spi_SequenceType Sequence) { return Spi_DoTransmit(Sequence); }
Std_ReturnType Spi_AsyncTransmit(Spi_SequenceType Sequence) { return Spi_DoTransmit(Sequence); }

Spi_StatusType Spi_GetStatus(void)
{
    if (!Spi_ConfigPtr) return SPI_IDLE;
    for (uint8_t i = 0; i < 16; ++i)
        if (Spi_SeqResults[i] == SPI_SEQ_PENDING) return SPI_BUSY;
    return SPI_IDLE;
}
Spi_JobResultType Spi_GetJobResult(Spi_JobType Job) { return Spi_JobResults[Job & 0x0F]; }
Spi_SeqResultType Spi_GetSequenceResult(Spi_SequenceType Sequence) { return Spi_SeqResults[Sequence & 0x0F]; }
Std_ReturnType Spi_Cancel(Spi_SequenceType Sequence)
{
    if (Sequence >= 16) return E_NOT_OK;
    Spi_SeqResults[Sequence] = SPI_SEQ_CANCELED;
    return E_OK;
}
void Spi_SetAsyncMode(Spi_AsyncModeType Mode) { Spi_AsyncMode = Mode; }
void Spi_MainFunction_Handling(void) { (void)Spi_AsyncMode; }
void Spi_MainFunction_Driving(void) { }
void Spi_GetVersionInfo(Std_VersionInfoType *v)
{
    if (!v) return;
    v->vendorID = 0U; v->moduleID = SPI_MODULE_ID;
    v->sw_major_version = 1U; v->sw_minor_version = 0U; v->sw_patch_version = 0U;
}
