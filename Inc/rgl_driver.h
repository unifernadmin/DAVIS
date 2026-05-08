#ifndef RGL_DRIVER_H
#define RGL_DRIVER_H

#include <stdint.h>
#include "sensors_driver.h"

/* ============================================================
   RGL STATE
   ============================================================ */
typedef enum {
    RGL_NORMAL     = 0,  /* flat — all gears allowed         */
    RGL_RESTRICTED = 1,  /* tilt — 4th/5th blocked           */
} RGL_State_t;

/* ============================================================
   PUBLIC API
   ============================================================ */
void        RGL_Init(void);
void        RGL_Update(void);        /* call every main loop — ENGINE ON   */
RGL_State_t RGL_GetState(void);
Gear_t      RGL_GetAllowedGear(void);/* returns actual gear or blocked gear */
uint8_t     RGL_IsGearBlocked(void); /* 1 = current gear attempt blocked   */
void        RGL_UpdateLCD(void);     /* handles warning on LCD row 1        */

#endif /* RGL_DRIVER_H */
