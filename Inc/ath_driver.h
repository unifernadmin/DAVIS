#ifndef ATH_DRIVER_H
#define ATH_DRIVER_H

#include <stdint.h>

/* ============================================================
   ATH STATE
   ============================================================ */
typedef enum {
    ATH_OFF = 0,
    ATH_ON  = 1
} ATH_State_t;

/* ============================================================
   TERRAIN STATE
   ============================================================ */
typedef enum {
    TERRAIN_SMOOTH = 0,
    TERRAIN_ROUGH  = 1
} ATH_Terrain_t;

/* ============================================================
   PUBLIC API
   ============================================================ */
void          ATH_Init(void);         /* call on ENGINE ON — loads EEPROM pref  */
void          ATH_Update(void);       /* call every main loop                   */
void          ATH_Toggle(void);       /* call on key A press                    */
ATH_State_t   ATH_GetState(void);
ATH_Terrain_t ATH_GetTerrain(void);
void          ATH_UpdateLCD(void);    /* updates Page 0 cycling status          */
void          ATH_NotifyObstacle(void); /* call when obstacle DETECTED via UART */

#endif /* ATH_DRIVER_H */
