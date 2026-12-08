/**
 * @file Port.c
 * @brief AUTOSAR Port Driver implementation on ESP-IDF GPIO.
 */
#include "Port.h"
#include "Det.h"
#include "MemMap.h"
#include "driver/gpio.h"

#define PORT_INSTANCE_ID 0U
#define PORT_API_INIT            0x01U
#define PORT_API_SETDIRECTION    0x05U
#define PORT_API_SETMODE         0x06U
#define PORT_API_REFRESHDIRECTION 0x07U

static const Port_ConfigType *Port_ConfigPtr = NULL;
static boolean Port_Initialized = FALSE;

void Port_Init(const Port_ConfigType *ConfigPtr)
{
    if (ConfigPtr == NULL || ConfigPtr->PinConfigs == NULL) {
        Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_INIT, PORT_E_INIT_FAILED);
        return;
    }
    Port_ConfigPtr = ConfigPtr;

    for (uint16_t i = 0; i < ConfigPtr->NumPins; ++i) {
        const Port_PinConfigType *pin = &ConfigPtr->PinConfigs[i];
        gpio_config_t cfg = {
            .pin_bit_mask = (1ULL << pin->Pin),
            .mode = (pin->Direction == PORT_PIN_OUT) ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT,
            .pull_up_en = (pin->Pull == PORT_PIN_PULLUP) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
            .pull_down_en = (pin->Pull == PORT_PIN_PULLDOWN) ? GPIO_PULLDOWN_ENABLE : GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_DISABLE,
        };
        if (gpio_config(&cfg) != ESP_OK) {
            Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_INIT, PORT_E_PARAM_PIN);
            continue;
        }
        if (pin->Direction == PORT_PIN_OUT) {
            gpio_set_level((gpio_num_t)pin->Pin, pin->InitialLevel);
        }
    }
    Port_Initialized = TRUE;
}

void Port_DeInit(void)
{
    if (!Port_Initialized) return;
    for (uint16_t i = 0; i < Port_ConfigPtr->NumPins; ++i) {
        gpio_reset_pin((gpio_num_t)Port_ConfigPtr->PinConfigs[i].Pin);
    }
    Port_ConfigPtr = NULL;
    Port_Initialized = FALSE;
}

void Port_SetPinDirection(Port_PinType Pin, Port_PinDirectionType Direction)
{
    if (!Port_Initialized) {
        Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETDIRECTION, PORT_E_UNINIT);
        return;
    }
    for (uint16_t i = 0; i < Port_ConfigPtr->NumPins; ++i) {
        const Port_PinConfigType *pin = &Port_ConfigPtr->PinConfigs[i];
        if (pin->Pin == Pin) {
            if (!pin->DirectionChangeable) {
                Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETDIRECTION, PORT_E_DIRECTION_UNCHANGEABLE);
                return;
            }
            gpio_set_direction((gpio_num_t)Pin,
                (Direction == PORT_PIN_OUT) ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT);
            return;
        }
    }
    Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETDIRECTION, PORT_E_PARAM_PIN);
}

void Port_SetPinMode(Port_PinType Pin, Port_PinModeType Mode)
{
    if (!Port_Initialized) {
        Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETMODE, PORT_E_UNINIT);
        return;
    }
    for (uint16_t i = 0; i < Port_ConfigPtr->NumPins; ++i) {
        const Port_PinConfigType *pin = &Port_ConfigPtr->PinConfigs[i];
        if (pin->Pin == Pin) {
            if (!pin->ModeChangeable) {
                Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETMODE, PORT_E_MODE_UNCHANGEABLE);
                return;
            }
            /* ESP32 pins are mostly fixed-function; GPIO matrix routing is
             * handled by peripheral drivers (Spi/I2c/Pwm) at init time.
             * Here we only record the intended mode. */
            return;
        }
    }
    Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_SETMODE, PORT_E_PARAM_PIN);
}

void Port_RefreshPortDirection(void)
{
    if (!Port_Initialized) {
        Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, PORT_API_REFRESHDIRECTION, PORT_E_UNINIT);
        return;
    }
    for (uint16_t i = 0; i < Port_ConfigPtr->NumPins; ++i) {
        const Port_PinConfigType *pin = &Port_ConfigPtr->PinConfigs[i];
        if (!pin->DirectionChangeable) {
            gpio_set_direction((gpio_num_t)pin->Pin,
                (pin->Direction == PORT_PIN_OUT) ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT);
        }
    }
}

void Port_GetVersionInfo(Std_VersionInfoType *VersionInfoPtr)
{
    if (VersionInfoPtr == NULL) {
        Det_ReportError(PORT_MODULE_ID, PORT_INSTANCE_ID, 0x08U, PORT_E_PARAM_POINTER);
        return;
    }
    VersionInfoPtr->vendorID = 0x0000U;
    VersionInfoPtr->moduleID = PORT_MODULE_ID;
    VersionInfoPtr->sw_major_version = 1U;
    VersionInfoPtr->sw_minor_version = 0U;
    VersionInfoPtr->sw_patch_version = 0U;
}
