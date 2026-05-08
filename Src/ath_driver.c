#include "ath_driver.h"
#include "main.h"

/* ============================================================
   PRIVATE STATE
   ============================================================ */
static ATH_State_t   ath_state       = ATH_OFF;
static ATH_Terrain_t ath_terrain     = TERRAIN_SMOOTH;

/* piezo counting */
static uint8_t  piezo_spike_count    = 0;
static uint32_t piezo_sample_timer   = 0;

/* publish timer */
static uint32_t ath_publish_timer    = 0;

/* ============================================================
   PRIVATE — READ PIEZO + CLASSIFY TERRAIN
   Called continuously — non blocking
   ============================================================ */
static void ATH_SamplePiezo(void)
{
    /* sample every 100ms */
    if (!SysTick_CheckPeriod(&piezo_sample_timer, 100)) return;

    uint16_t piezo = Sensors_GetPiezo();

    if (piezo > ATH_PIEZO_THRESHOLD)
    {
        piezo_spike_count++;

        if (piezo_spike_count >= ATH_PIEZO_COUNT)
        {
            ath_terrain       = TERRAIN_ROUGH;
            piezo_spike_count = 0; /* reset after confirmed */
        }
    }
    else
    {
        /* smooth — reset spike count */
        piezo_spike_count = 0;
        ath_terrain       = TERRAIN_SMOOTH;
    }
}

/* ============================================================
   PRIVATE — PUBLISH ATH STATE
   ============================================================ */
static void ATH_Publish(void)
{
    UART_Publish("davis/system/ath",
                 ath_state == ATH_ON ? "ON" : "OFF");

    UART_Publish("davis/telemetry/terrain",
                 ath_terrain == TERRAIN_ROUGH ? "ROUGH" : "SMOOTH");
}

/* ============================================================
   PRIVATE — SEND STOP MODE TO VEHICLE
   ============================================================ */
static void ATH_SendStopMode(void)
{
    if (ath_state == ATH_ON && ath_terrain == TERRAIN_ROUGH)
        UART_Publish("davis/vehicle/stop_mode", "GRADUAL");
    else
        UART_Publish("davis/vehicle/stop_mode", "HARD");
}

/* ============================================================
   PUBLIC — ATH_Init
   Call on ENGINE ON state entry
   Loads ATH preference from EEPROM
   ============================================================ */
void ATH_Init(void)
{
    /* load preference from EEPROM */
    RTC_Pause();
    uint8_t pref = EEPROM_ReadByte(EE_ATH_PREFERENCE);
    RTC_Resume();

    ath_state         = (pref == 1) ? ATH_ON : ATH_OFF;
    ath_terrain       = TERRAIN_SMOOTH;
    piezo_spike_count = 0;
    piezo_sample_timer = 0;
    ath_publish_timer  = 0;

    /* inform vehicle of initial ATH state */
    UART_Publish("davis/vehicle/ath_enable",
                 ath_state == ATH_ON ? "ON" : "OFF");

    /* publish initial state */
    ATH_Publish();
}

/* ============================================================
   PUBLIC — ATH_Toggle
   Call on key A press
   ============================================================ */
void ATH_Toggle(void)
{
    ath_state = (ath_state == ATH_ON) ? ATH_OFF : ATH_ON;

    /* save to EEPROM */
    RTC_Pause();
    EEPROM_WriteByte(EE_ATH_PREFERENCE, (uint8_t)ath_state);
    RTC_Resume();

    /* inform vehicle */
    UART_Publish("davis/vehicle/ath_enable",
                 ath_state == ATH_ON ? "ON" : "OFF");

    /* publish */
    ATH_Publish();

    /* LCD feedback on row 1 briefly — handled by UpdateLCD */
    UART_Publish("davis/system/alert",
                 ath_state == ATH_ON ? "ATH:ON" : "ATH:OFF");
}

/* ============================================================
   PUBLIC — ATH_NotifyObstacle
   Call when UART receives "OBSTACLE:DETECTED"
   STM32 reads piezo at this moment and decides stop mode
   ============================================================ */
void ATH_NotifyObstacle(void)
{
    /* read piezo immediately on obstacle detection */
    uint16_t piezo = Sensors_GetPiezo();

    /* quick terrain check on obstacle event */
    if (ath_state == ATH_ON)
    {
        if (piezo > ATH_PIEZO_THRESHOLD)
            piezo_spike_count++;

        if (piezo_spike_count >= ATH_PIEZO_COUNT)
        {
            ath_terrain       = TERRAIN_ROUGH;
            piezo_spike_count = 0;
        }
    }

    /* send stop mode to vehicle immediately */
    ATH_SendStopMode();

    /* publish terrain state */
    UART_Publish("davis/telemetry/terrain",
                 ath_terrain == TERRAIN_ROUGH ? "ROUGH" : "SMOOTH");
}

/* ============================================================
   PUBLIC — ATH_Update
   Call every main loop in ENGINE ON state
   ============================================================ */
void ATH_Update(void)
{
    /* continuously sample piezo for terrain */
    if (ath_state == ATH_ON)
        ATH_SamplePiezo();

    /* publish every 2s */
    if (SysTick_CheckPeriod(&ath_publish_timer, 2000))
        ATH_Publish();
}

/* ============================================================
   PUBLIC — ATH_UpdateLCD
   Updates ATH status in ENGINE ON Page 0 cycling row 1
   Called by LCD manager — only when no warning active
   ============================================================ */
void ATH_UpdateLCD(void)
{
    /* ATH status shown as part of cycling row 1 */
    /* Format: "ATH:ON  RGL:ON  " */
    /* This is called from main LCD cycling manager */
    LCD_SetCursor(1, 0);
    LCD_SendString("ATH:");
    LCD_SendString(ath_state == ATH_ON ? "ON " : "OFF");
    LCD_SendString(" RGL:");
    LCD_SendString(RGL_GetState() == RGL_RESTRICTED ? "RSTRD" : "NORM ");
}

/* ============================================================
   PUBLIC — ATH_GetState
   ============================================================ */
ATH_State_t ATH_GetState(void)
{
    return ath_state;
}

/* ============================================================
   PUBLIC — ATH_GetTerrain
   ============================================================ */
ATH_Terrain_t ATH_GetTerrain(void)
{
    return ath_terrain;
}
