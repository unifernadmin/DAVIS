#ifndef PSC_DRIVER_H
#define PSC_DRIVER_H

#include <stdint.h>

/* ============================================================
   PSC RESULT
   ============================================================ */
typedef enum {
    PSC_ALLOW   = 0,
    PSC_WARNING = 1,
    PSC_BLOCK   = 2
} PSC_Result_t;

/* ============================================================
   PSC FLAGS
   ============================================================ */
typedef struct {
    uint8_t obstacle_block;    /* BLOCK — obstacle in front            */
    uint8_t smoke_temp_block;  /* BLOCK — smoke + high temperature     */
    uint8_t smoke_warn;        /* WARN  — smoke only                   */
    uint8_t fuel_warn;         /* WARN  — fuel below 2L               */
    uint8_t ldr_warn;          /* WARN  — night detected               */
    uint8_t tilt_warn;         /* WARN  — vehicle tilted while parked  */
} PSC_Flags_t;

/* ============================================================
   PUBLIC API
   ============================================================ */
void         PSC_Init(void);        /* call at boot — starts warmup timer  */
PSC_Result_t PSC_Run(void);         /* call on UNLOCKED state entry         */
PSC_Result_t PSC_GetResult(void);   /* get last result without re-running   */
PSC_Flags_t* PSC_GetFlags(void);    /* get last flags                       */
float        PSC_GetFuelLiters(void);/* get mapped fuel level               */
void         PSC_UpdateLCD(void);   /* call in main loop — handles blink    */
uint8_t      PSC_IsWarmupDone(void);/* check if smoke sensor ready          */

#endif /* PSC_DRIVER_H */
