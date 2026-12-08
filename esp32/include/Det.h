/**
 * @file Det.h
 * @brief Default Error Tracer - development error reporting (SWS_BSWGeneral)
 *
 * This is a minimal DET implementation for the MCAL layer. In a full AUTOSAR
 * stack the DET is provided by the BSW; here we implement a lightweight
 * version that logs via ESP-IDF and can be replaced by the real DET later.
 */
#ifndef DET_H
#define DET_H

#include "Std_Types.h"

/* Module IDs (from AUTOSAR BSW Module List) */
#define DET_MODULE_ID       0x0AU
#define MCU_MODULE_ID       0x65U
#define PORT_MODULE_ID      0x7CU
#define DIO_MODULE_ID       0x78U
#define I2C_MODULE_ID       0x7DU
#define SPI_MODULE_ID       0x53U
#define CAN_MODULE_ID       0x5EU

/* DET error codes */
typedef uint16_t Det_ErrorType;

/** Report a development error. Returns E_OK if accepted. */
Std_ReturnType Det_ReportError(uint16_t ModuleId, uint8_t InstanceId,
                               uint8_t ApiId, uint8_t ErrorCode);

/** Report a runtime error. */
Std_ReturnType Det_ReportRuntimeError(uint16_t ModuleId, uint8_t InstanceId,
                                      uint8_t ApiId, uint8_t ErrorCode);

/** Report a transient (production) error. */
Std_ReturnType Det_ReportTransientFault(uint16_t ModuleId, uint8_t InstanceId,
                                        uint8_t ApiId, uint8_t ErrorCode);

#endif /* DET_H */
