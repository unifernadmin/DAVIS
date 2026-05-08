#ifndef CCH_DRIVER_H
#define CCH_DRIVER_H

#include <stdint.h>

/* ============================================================
   CCH LEVEL
   ============================================================ */
typedef enum {
    CCH_MANUAL    = 0,
    CCH_REMOTE    = 1,
    CCH_AUTO      = 2,
    CCH_SAFE_STOP = 3
} CCH_Level_t;

/* ============================================================
   CCH MODE SOURCE
   Tracks how remote was enabled
   ============================================================ */
typedef enum {
    REMOTE_OFF        = 0,
    REMOTE_AUTO       = 1,  /* enabled by inactivity — disabled on keypad resume */
    REMOTE_MANUAL     = 2,  /* enabled by key C — stays until C again            */
} CCH_RemoteSource_t;

/* ============================================================
   PUBLIC API
   ============================================================ */
void        CCH_Init(void);
void        CCH_Update(void);          /* call every main loop — ENGINE ON  */
void        CCH_NotifyKeypad(void);    /* call when movement key pressed    */
void        CCH_NotifyIR(void);        /* call when IR signal received      */
void        CCH_CycleMode(void);       /* call on key C press               */
void        CCH_ConfirmAuto(void);     /* call on key 9 press               */
void        CCH_UpdateLCD(void);       /* handles CCH warnings on LCD row1  */
CCH_Level_t CCH_GetLevel(void);
uint8_t     CCH_IsRemoteActive(void);
uint8_t     CCH_IsAutoActive(void);
uint8_t     CCH_GetWarningPriority(void); /* returns WARN_PRIORITY_CCH or 0 */

#endif /* CCH_DRIVER_H */
