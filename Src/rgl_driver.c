#include "rgl_driver.h"
#include "main.h"

/* ============================================================
   PRIVATE STATE
   ============================================================ */
static RGL_State_t rgl_state        = RGL_NORMAL;
static Gear_t      rgl_current_gear = GEAR_NEUTRAL;
static Gear_t      rgl_last_allowed = GEAR_NEUTRAL;
static uint8_t     rgl_gear_blocked = 0;

/* tilt readings */
static float rgl_fwd_tilt  = 0.0f;
static float rgl_side_tilt = 0.0f;

/* LCD warning blink */
static uint32_t rgl_blink_timer = 0;
static uint8_t  rgl_blink_state = 0;

/* MQTT publish period */
static uint32_t rgl_publish_timer = 0;

/* ============================================================
   PRIVATE — CHECK TILT
   ============================================================ */
static void RGL_CheckTilt(void)
{
    rgl_fwd_tilt  = LIS3DSH_GetForwardTilt();
    rgl_side_tilt = LIS3DSH_GetSideTilt();

    float fwd_abs  = rgl_fwd_tilt  < 0 ? -rgl_fwd_tilt  : rgl_fwd_tilt;
    float side_abs = rgl_side_tilt < 0 ? -rgl_side_tilt : rgl_side_tilt;

    if (fwd_abs > RGL_TILT_THRESHOLD || side_abs > RGL_TILT_THRESHOLD)
        rgl_state = RGL_RESTRICTED;
    else
        rgl_state = RGL_NORMAL;
}

/* ============================================================
   PRIVATE — EVALUATE GEAR
   ============================================================ */
static void RGL_EvaluateGear(void)
{
    rgl_current_gear = Sensors_GetGear();

    if (rgl_state == RGL_RESTRICTED)
    {
        /* 4th and 5th blocked — keep last allowed gear */
        if (rgl_current_gear == GEAR_4 || rgl_current_gear == GEAR_5)
        {
            rgl_gear_blocked = 1;
            /* do NOT update rgl_last_allowed — keep previous */
        }
        else
        {
            rgl_gear_blocked = 0;
            rgl_last_allowed = rgl_current_gear;
        }
    }
    else
    {
        /* flat — all gears allowed */
        rgl_gear_blocked = 0;
        rgl_last_allowed = rgl_current_gear;
    }
}

/* ============================================================
   PRIVATE — PUBLISH RGL STATE
   ============================================================ */
static void RGL_Publish(void)
{
    /* publish current allowed gear */
    UART_Publish("davis/system/gear",
                 Gear_ToString(rgl_last_allowed));

    /* publish RGL state */
    UART_Publish("davis/system/rgl",
                 rgl_state == RGL_RESTRICTED ? "RESTRICTED" : "NORMAL");

    /* publish tilt */
    if      (rgl_fwd_tilt >  RGL_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_forward", "DOWNHILL");
    else if (rgl_fwd_tilt < -RGL_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_forward", "UPHILL");
    else
        UART_Publish("davis/telemetry/tilt_forward", "FLAT");

    if      (rgl_side_tilt >  RGL_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_side", "LEAN LEFT");
    else if (rgl_side_tilt < -RGL_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_side", "LEAN RIGHT");
    else
        UART_Publish("davis/telemetry/tilt_side", "STABLE");
}

/* ============================================================
   PUBLIC — RGL_Init
   ============================================================ */
void RGL_Init(void)
{
    rgl_state        = RGL_NORMAL;
    rgl_current_gear = GEAR_NEUTRAL;
    rgl_last_allowed = GEAR_NEUTRAL;
    rgl_gear_blocked = 0;
    rgl_blink_timer  = 0;
    rgl_blink_state  = 0;
    rgl_publish_timer = 0;
}

/* ============================================================
   PUBLIC — RGL_Update
   Call every main loop iteration in ENGINE ON state
   ============================================================ */
void RGL_Update(void)
{
    /* check tilt */
    RGL_CheckTilt();

    /* evaluate gear */
    RGL_EvaluateGear();

    /* publish every 1s */
    if (SysTick_CheckPeriod(&rgl_publish_timer, 1000))
        RGL_Publish();
}

/* ============================================================
   PUBLIC — RGL_UpdateLCD
   Writes warning to ENGINE ON Page 0 Row 1
   Called by LCD manager in main loop
   Only writes if RGL is highest active warning
   ============================================================ */
void RGL_UpdateLCD(void)
{
    if (!rgl_gear_blocked) return;

    /* blink warning — 400ms period */
    if (SysTick_CheckPeriod(&rgl_blink_timer, 400))
        rgl_blink_state = !rgl_blink_state;

    LCD_SetCursor(1, 0);
    if (rgl_blink_state)
    {
        /* show tilt direction */
        float fwd_abs  = rgl_fwd_tilt  < 0 ? -rgl_fwd_tilt  : rgl_fwd_tilt;
        float side_abs = rgl_side_tilt < 0 ? -rgl_side_tilt : rgl_side_tilt;

        if (side_abs >= fwd_abs)
        {
            if (rgl_side_tilt > 0)
                LCD_SendString("LEAN LEFT  WARN!");
            else
                LCD_SendString("LEAN RIGHT WARN!");
        }
        else
        {
            if (rgl_fwd_tilt > 0)
                LCD_SendString("DOWNHILL WARNING");
            else
                LCD_SendString("UPHILL WARNING! ");
        }
    }
    else
        LCD_SendString("                ");

    Buzzer_Beep(50);
}

/* ============================================================
   PUBLIC — RGL_GetState
   ============================================================ */
RGL_State_t RGL_GetState(void)
{
    return rgl_state;
}

/* ============================================================
   PUBLIC — RGL_GetAllowedGear
   ============================================================ */
Gear_t RGL_GetAllowedGear(void)
{
    return rgl_last_allowed;
}

/* ============================================================
   PUBLIC — RGL_IsGearBlocked
   ============================================================ */
uint8_t RGL_IsGearBlocked(void)
{
    return rgl_gear_blocked;
}
