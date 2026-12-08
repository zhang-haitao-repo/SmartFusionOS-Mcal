/**
 * @file Port.h
 * @brief AUTOSAR Port Driver - pin configuration (SWS_PortDriver)
 *
 * Port is the foundation module: it configures pin direction, mode, initial
 * level and pull resistors. It does NOT read/write pins (that is Dio's job).
 */
#ifndef PORT_H
#define PORT_H

#include "Std_Types.h"

/* Port pin type (AUTOSAR Pin symbolic name / ESP32 GPIO number) */
typedef uint16_t Port_PinType;

/* Port pin direction (SWS_PortDriver) */
typedef enum {
    PORT_PIN_IN  = 0x00,
    PORT_PIN_OUT = 0x01
} Port_PinDirectionType;

/* Port pin mode - ESP32 specific extension beyond AUTOSAR standard modes */
typedef enum {
    PORT_PIN_MODE_GPIO = 0,
    PORT_PIN_MODE_ADC,
    PORT_PIN_MODE_SPI,
    PORT_PIN_MODE_I2C,
    PORT_PIN_MODE_PWM,
    PORT_PIN_MODE_UART,
    PORT_PIN_MODE_CAN,
    PORT_PIN_MODE_ALT1
} Port_PinModeType;

/* Internal resistor selection */
typedef enum {
    PORT_PIN_NOPULL = 0,
    PORT_PIN_PULLUP,
    PORT_PIN_PULLDOWN
} Port_PinPullType;

/* Pin configuration (compile-time, one per configured pin) */
typedef struct {
    uint16_t              Pin;             /* ESP32 GPIO number */
    Port_PinDirectionType Direction;
    Port_PinModeType      Mode;
    uint8_t               InitialLevel;    /* STD_HIGH / STD_LOW */
    Port_PinPullType      Pull;
    boolean               DirectionChangeable;
    boolean               ModeChangeable;
} Port_PinConfigType;

/* Port configuration set */
typedef struct {
    const Port_PinConfigType *PinConfigs;
    uint16_t                  NumPins;
} Port_ConfigType;

/* API (SWS_PortDriver chapter 8.3) */
void     Port_Init(const Port_ConfigType *ConfigPtr);
void     Port_DeInit(void);
void     Port_SetPinDirection(Port_PinType Pin, Port_PinDirectionType Direction);
void     Port_SetPinMode(Port_PinType Pin, Port_PinModeType Mode);
void     Port_RefreshPortDirection(void);
void     Port_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr);

/* DET error codes (SWS_PortDriver) */
#define PORT_E_PARAM_PIN         0x0AU
#define PORT_E_DIRECTION_UNCHANGEABLE 0x0BU
#define PORT_E_INIT_FAILED       0x0CU
#define PORT_E_PARAM_POINTER     0x0EU
#define PORT_E_MODE_UNCHANGEABLE 0x0FU
#define PORT_E_UNINIT            0x10U

#endif /* PORT_H */
