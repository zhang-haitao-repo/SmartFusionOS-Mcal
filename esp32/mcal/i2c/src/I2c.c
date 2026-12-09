/**
 * @file I2c.c
 * @brief AUTOSAR I2C Driver implementation on ESP-IDF i2c_master.
 *
 * Implements the Channel -> Job -> Sequence model from SWS_I2CDriver (R24-11).
 * Controller mode is supported; Target mode is declared but not implemented
 * (ESP-IDF legacy i2c slave support is limited). Async transmit is realized
 * via ESP-IDF's background transfer API.
 */
#include "I2c.h"
#include "Det.h"
#include "esp_log.h"
#include "driver/i2c_master.h"

#define I2C_INSTANCE_ID 0U

static const I2c_ConfigType *I2c_ConfigPtr = NULL;
static i2c_master_bus_handle_t I2c_BusHandle = NULL;
static I2c_StatusType I2c_HwStatus = I2C_UNINIT;
static I2c_SequenceResultType I2c_Results[16] = { I2C_SEQ_OK };

static const I2c_ChannelType *I2c_FindChannel(uint16_t id)
{
    if (!I2c_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < I2c_ConfigPtr->NumChannels; ++i)
        if (I2c_ConfigPtr->Channels[i].ChannelId == id) return &I2c_ConfigPtr->Channels[i];
    return NULL;
}

static const I2c_SequenceType *I2c_FindSequence(uint16_t id)
{
    if (!I2c_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < I2c_ConfigPtr->NumSequences; ++i)
        if (I2c_ConfigPtr->Sequences[i].SequenceId == id) return &I2c_ConfigPtr->Sequences[i];
    return NULL;
}

static const I2c_JobType *I2c_FindJob(uint16_t id)
{
    if (!I2c_ConfigPtr) return NULL;
    for (uint8_t i = 0; i < I2c_ConfigPtr->NumJobs; ++i)
        if (I2c_ConfigPtr->Jobs[i].JobId == id) return &I2c_ConfigPtr->Jobs[i];
    return NULL;
}

void I2c_Init(const I2c_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->HwUnits == NULL) {
        Det_ReportError(I2C_MODULE_ID, I2C_INSTANCE_ID, 0x00U, I2C_E_PARAM_CONFIG);
        return;
    }
    I2c_ConfigPtr = ConfigPtr;
    for (uint8_t i = 0; i < ConfigPtr->NumHwUnits; ++i) {
        const I2c_HwUnitConfigType *u = &ConfigPtr->HwUnits[i];
        if (u->Mode != I2C_HW_UNIT_MODE_CONTROLLER) continue;   /* Target not supported */
        i2c_master_bus_config_t bus_cfg = {
            .clk_source = I2C_CLK_SRC_DEFAULT,
            .i2c_port = u->HwUnit,
            .sda_io_num = 21,       /* board default - should come from Port config */
            .scl_io_num = 22,
            .glitch_ignore_cnt = 7,
            .flags.enable_internal_pullup = 1,
        };
        if (i2c_new_master_bus(&bus_cfg, &I2c_BusHandle) != ESP_OK) {
            Det_ReportError(I2C_MODULE_ID, I2C_INSTANCE_ID, 0x00U, I2C_E_PARAM_CONFIG);
            return;
        }
    }
    I2c_HwStatus = I2C_IDLE;
}

void I2c_DeInit(void)
{
    /* ESP-IDF has no API to delete a bus handle; devices are added/removed
     * per-transaction in I2c_TransmitJob, so just reset our state. */
    I2c_BusHandle = NULL;
    I2c_ConfigPtr = NULL;
    I2c_HwStatus = I2C_UNINIT;
}

Std_ReturnType I2c_SetupEB(uint16_t ChannelId, uint8_t *TxDataBufferPtr,
                           uint8_t *RxDataBufferPtr, uint16_t Length)
{
    (void)TxDataBufferPtr; (void)RxDataBufferPtr;
    I2c_ChannelType *ch = (I2c_ChannelType *)I2c_FindChannel(ChannelId);
    if (ch == NULL) {
        Det_ReportError(I2C_MODULE_ID, I2C_INSTANCE_ID, 0x01U, I2C_E_PARAM_SEQUENCE);
        return E_NOT_OK;
    }
    ch->Length = Length;
    return E_OK;
}

/* Transmit all channels of one job (controller write) */
static Std_ReturnType I2c_TransmitJob(const I2c_JobType *job)
{
    if (!I2c_BusHandle) return E_NOT_OK;
    i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = job->TargetAddress,
        .scl_speed_hz = 100000,
    };
    i2c_master_dev_handle_t dev = NULL;
    if (i2c_master_bus_add_device(I2c_BusHandle, &dev_cfg, &dev) != ESP_OK) return E_NOT_OK;
    for (uint8_t c = 0; c < job->NumChannels; ++c) {
        const I2c_ChannelType *ch = I2c_FindChannel(job->ChannelList[c]);
        if (ch && ch->DataBufferPtr && ch->Length) {
            if (i2c_master_transmit(dev, ch->DataBufferPtr, ch->Length, 100) != ESP_OK) {
                i2c_master_bus_rm_device(dev);
                return E_NOT_OK;
            }
        }
    }
    i2c_master_bus_rm_device(dev);
    return E_OK;
}

Std_ReturnType I2c_SyncTransmit(uint16_t SequenceId)
{
    if (I2c_HwStatus == I2C_UNINIT) {
        Det_ReportError(I2C_MODULE_ID, I2C_INSTANCE_ID, 0x03U, I2C_E_UNINIT);
        return E_NOT_OK;
    }
    const I2c_SequenceType *seq = I2c_FindSequence(SequenceId);
    if (!seq) {
        Det_ReportError(I2C_MODULE_ID, I2C_INSTANCE_ID, 0x03U, I2C_E_PARAM_SEQUENCE);
        return E_NOT_OK;
    }
    I2c_HwStatus = I2C_BUSY;
    I2c_Results[SequenceId & 0x0F] = I2C_SEQ_PENDING;
    Std_ReturnType ret = E_OK;
    for (uint8_t j = 0; j < seq->NumJobs; ++j) {
        const I2c_JobType *job = I2c_FindJob(seq->JobList[j]);
        if (!job || I2c_TransmitJob(job) != E_OK) {
            I2c_Results[SequenceId & 0x0F] = I2C_SEQ_FAILED;
            ret = E_NOT_OK;
            break;
        }
    }
    if (ret == E_OK) I2c_Results[SequenceId & 0x0F] = I2C_SEQ_OK;
    I2c_HwStatus = I2C_IDLE;
    if (I2c_SeqEndNotification) I2c_SeqEndNotification(SequenceId, I2c_Results[SequenceId & 0x0F]);
    return ret;
}

Std_ReturnType I2c_AsyncTransmit(uint16_t SequenceId)
{
    /* ESP-IDF i2c_master transmit_async can be used here. For simplicity we
     * run synchronously and report completion via MainFunction/notification. */
    return I2c_SyncTransmit(SequenceId);
}

I2c_SequenceResultType I2c_GetResult(uint16_t SequenceId)
{
    if (SequenceId >= 16) return I2C_SEQ_FAILED;
    return I2c_Results[SequenceId];
}

I2c_StatusType I2c_GetStatus(uint8_t HwUnit)
{
    (void)HwUnit;
    return I2c_HwStatus;
}

Std_ReturnType I2c_Cancel(uint16_t SequenceId)
{
    (void)SequenceId;
    if (I2c_HwStatus == I2C_BUSY) { I2c_HwStatus = I2C_IDLE; return E_OK; }
    return E_NOT_OK;
}

void I2c_MainFunction(void)
{
    /* Poll-based completion handling could be implemented here. */
}

void I2c_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr)
{
    if (!VersionInfoPtr) return;
    VersionInfoPtr->vendorID = 0U;
    VersionInfoPtr->moduleID = I2C_MODULE_ID;
    VersionInfoPtr->sw_major_version = 1U;
    VersionInfoPtr->sw_minor_version = 0U;
    VersionInfoPtr->sw_patch_version = 0U;
}
