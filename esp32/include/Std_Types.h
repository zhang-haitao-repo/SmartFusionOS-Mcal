/**
 * @file Std_Types.h
 * @brief AUTOSAR Standard Types (per AUTOSAR_CP_SWS_StandardTypes)
 *
 * Standard fixed-width types and return values shared by all BSW modules.
 */
#ifndef STD_TYPES_H
#define STD_TYPES_H

#include <stdint.h>
#include <stddef.h>

/*---------------------------------------------------------------------------*/
/* Standard return type                                                       */
/*---------------------------------------------------------------------------*/
typedef uint8_t Std_ReturnType;

#ifndef E_OK
#define E_OK        ((Std_ReturnType)0x00U)
#endif
#ifndef E_NOT_OK
#define E_NOT_OK    ((Std_ReturnType)0x01U)
#endif

/*---------------------------------------------------------------------------*/
/* Standard boolean                                                           */
/*---------------------------------------------------------------------------*/
typedef uint8_t boolean;

#ifndef TRUE
#define TRUE    ((boolean)1U)
#endif
#ifndef FALSE
#define FALSE   ((boolean)0U)
#endif

/*---------------------------------------------------------------------------*/
/* Standard levels                                                            */
/*---------------------------------------------------------------------------*/
#define STD_HIGH    ((uint8_t)1U)
#define STD_LOW     ((uint8_t)0U)

/*---------------------------------------------------------------------------*/
/* Version info structure template (SWS_BSWGeneral)                          */
/*---------------------------------------------------------------------------*/
typedef struct {
    uint16_t vendorID;
    uint16_t moduleID;
    uint8_t  sw_major_version;
    uint8_t  sw_minor_version;
    uint8_t  sw_patch_version;
} Std_VersionInfoType;

#endif /* STD_TYPES_H */
