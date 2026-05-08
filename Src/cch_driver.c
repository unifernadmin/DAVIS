#include "cch_driver.h"
#include "main.h"

/* ============================================================
   PRIVATE STATE
   ============================================================ */
static CCH_Level_t       cch_level         = CCH_MANUAL;
static CCH_RemoteSource_t remote_source    = REMOTE_OFF;
static uint8_t           auto_active       = 0;

/* inactivity timers */
static uint32_t keypad_last_active         = 0;
static uint32_t ir_last_active             = 0;
static uint32_t response_timer             = 0;

/* state flags */
static uint8_t  waiting_for_auto_confirm   = 0;
static uint8_t  safe_stop_countdown        = 0;
static uint32_t countdown_timer            = 0;
static uint8_t  countdown_seconds          = 10;

/* LCD message */
static uint8_t  cch_warning_active         = 0;
static uint8_t  cch_lcd_msg_index          = 0;
static uint32_t cch_msg_timer              = 0;

/* MQTT publish */
static uint32_t cch_publish_timer          = 0;

/* IR placeholder hex codes — replace with actual values */
#define IR_FORWARD      0xE718FF00
#define IR_BACKWARD     0xAA000002
#define IR_LEFT         0xAA000003
#define IR_RIGHT        0xAA000004
#define IR_STOP         0xAA000005
#define IR_ARROW_UP     0xAA000006
#define IR_ARROW_DOWN   0xAA000007
#define IR_ARROW_LEFT   0xAA000008
#define IR_ARROW_RIGHT  0xAA000009
#define IR_ARROW_OK     0xAA00000A
#define IR_START_ENGINE 0xAA00000B
#define IR_ATH_TOGGLE   0xAA00000C
#define IR_HEADLIGHT    0xAA00000D
#define IR_CYCLE_MODE   0xAA00000E
#define IR_CONFIRM_AUTO 0xAA00000F
#define IR_EMRG_STOP    0xAA000010

/* ============================================================
   PRIVATE — STOP CAR VIA MQTT
   ============================================================ */
static void stopCar_MQTT(void)
{
    UART_Publish("davis/vehicle/move",     "STOP");
    UART_Publish("davis/vehicle/cch_mode", "SAFE_STOP");
}

/* ============================================================
   PRIVATE — SEND MOVEMENT VIA MQTT
   ============================================================ */
static void CCH_SendMove(const char *cmd)
{
    UART_Publish("davis/vehicle/move", cmd);
}

/* ============================================================
   PRIVATE — HANDLE IR CODE
   ============================================================ */
static void CCH_ProcessIR(uint32_t code)
{
    /* movement commands */
    if (code == IR_FORWARD   || code == IR_ARROW_UP)
        CCH_SendMove("FORWARD");
    else if (code == IR_BACKWARD || code == IR_ARROW_DOWN)
        CCH_SendMove("BACKWARD");
    else if (code == IR_LEFT     || code == IR_ARROW_LEFT)
        CCH_SendMove("LEFT");
    else if (code == IR_RIGHT    || code == IR_ARROW_RIGHT)
        CCH_SendMove("RIGHT");
    else if (code == IR_STOP     || code == IR_ARROW_OK)
        CCH_SendMove("STOP");

    /* confirm auto mode */
    else if (code == IR_CONFIRM_AUTO)
        CCH_ConfirmAuto();

    /* emergency stop */
    else if (code == IR_EMRG_STOP)
    {
        CCH_SendMove("STOP");
        UART_Publish("davis/system/alert", "EMRG STOP:REMOTE");
    }
}

/* ============================================================
   PRIVATE — ENABLE SAFE STOP
   ============================================================ */
static void CCH_TriggerSafeStop(void)
{
    cch_level            = CCH_SAFE_STOP;
    safe_stop_countdown  = 1;
    countdown_seconds    = 10;
    countdown_timer      = SysTick_GetTime();
    cch_warning_active   = 1;
    UART_Publish("davis/system/cch_level", "SAFE_STOP");
    UART_Publish("davis/system/alert",     "CCH:SAFE STOP!");
}

/* ============================================================
   PRIVATE — PUBLISH CCH STATE
   ============================================================ */
static void CCH_Publish(void)
{
    switch (cch_level)
    {
        case CCH_MANUAL:
            UART_Publish("davis/system/cch_level", "MANUAL");
            break;
        case CCH_REMOTE:
            UART_Publish("davis/system/cch_level", "REMOTE");
            break;
        case CCH_AUTO:
            UART_Publish("davis/system/cch_level", "AUTO");
            break;
        case CCH_SAFE_STOP:
            UART_Publish("davis/system/cch_level", "SAFE_STOP");
            break;
    }
}

/* ============================================================
   PUBLIC — CCH_Init
   Call on ENGINE ON state entry
   ============================================================ */
void CCH_Init(void)
{
    cch_level               = CCH_MANUAL;
    remote_source           = REMOTE_OFF;
    auto_active             = 0;
    keypad_last_active      = SysTick_GetTime();
    ir_last_active          = SysTick_GetTime();
    response_timer          = 0;
    waiting_for_auto_confirm = 0;
    safe_stop_countdown     = 0;
    countdown_seconds       = 10;
    cch_warning_active      = 0;
    cch_lcd_msg_index       = 0;
    cch_msg_timer           = 0;
    cch_publish_timer       = 0;

    /* publish initial state */
    UART_Publish("davis/system/cch_level", "MANUAL");
    UART_Publish("davis/vehicle/cch_mode", "MANUAL");
}

/* ============================================================
   PUBLIC — CCH_NotifyKeypad
   Call whenever movement key pressed (2,4,5,6,8)
   ============================================================ */
void CCH_NotifyKeypad(void)
{
    keypad_last_active = SysTick_GetTime();

    /* if remote was AUTO enabled — disable it, driver is back */
    if (remote_source == REMOTE_AUTO)
    {
        remote_source      = REMOTE_OFF;
        cch_level          = CCH_MANUAL;
        cch_warning_active = 0;
        UART_Publish("davis/system/cch_level", "MANUAL");
        UART_Publish("davis/system/alert",     "Driver active");
    }

    /* reset safe stop if active */
    if (safe_stop_countdown)
    {
        safe_stop_countdown  = 0;
        waiting_for_auto_confirm = 0;
        cch_warning_active   = 0;
    }
}

/* ============================================================
   PUBLIC — CCH_NotifyIR
   Call whenever valid IR signal received
   ============================================================ */
void CCH_NotifyIR(void)
{
    ir_last_active = SysTick_GetTime();

    /* reset waiting state if IR active */
    if (waiting_for_auto_confirm)
    {
        waiting_for_auto_confirm = 0;
        cch_warning_active       = 0;
    }
}

/* ============================================================
   PUBLIC — CCH_CycleMode
   Call on key C press
   Cycles: Manual → Remote → Auto → Manual
   ============================================================ */
void CCH_CycleMode(void)
{
    if (remote_source == REMOTE_MANUAL && !auto_active)
    {
        /* remote manually on → enable auto */
        auto_active  = 1;
        cch_level    = CCH_AUTO;
        UART_Publish("davis/vehicle/cch_mode", "AUTO_ON");
        UART_Publish("davis/system/cch_level", "AUTO");
        UART_Publish("davis/system/alert",     "Auto mode ON");
    }
    else if (auto_active)
    {
        /* auto on → back to manual */
        auto_active   = 0;
        remote_source = REMOTE_OFF;
        cch_level     = CCH_MANUAL;
        UART_Publish("davis/vehicle/cch_mode", "MANUAL");
        UART_Publish("davis/system/cch_level", "MANUAL");
        UART_Publish("davis/system/alert",     "Manual mode ON");
    }
    else
    {
        /* manual → enable remote manually */
        remote_source = REMOTE_MANUAL;
        cch_level     = CCH_REMOTE;
        UART_Publish("davis/system/cch_level", "REMOTE");
        UART_Publish("davis/system/alert",     "Remote mode ON");
    }
}

/* ============================================================
   PUBLIC — CCH_ConfirmAuto
   Call on key 9 press or IR confirm
   ============================================================ */
void CCH_ConfirmAuto(void)
{
    if (!waiting_for_auto_confirm) return;

    waiting_for_auto_confirm = 0;
    safe_stop_countdown      = 0;
    auto_active              = 1;
    cch_level                = CCH_AUTO;
    cch_warning_active       = 0;

    UART_Publish("davis/vehicle/cch_mode", "AUTO_ON");
    UART_Publish("davis/system/cch_level", "AUTO");
    UART_Publish("davis/system/alert",     "Auto mode ON");
}

/* ============================================================
   PUBLIC — CCH_Update
   Call every main loop iteration in ENGINE ON state
   ============================================================ */
void CCH_Update(void)
{
    uint32_t now = SysTick_GetTime();

    /* ---- Read IR ---- */
    uint32_t ir_code = 0;
    if (IR_ReadNEC(&ir_code))
    {
        CCH_NotifyIR();
        if (CCH_IsRemoteActive())
            CCH_ProcessIR(ir_code);
    }

    /* ---- Safe stop countdown ---- */
    if (safe_stop_countdown)
    {
        if (SysTick_CheckPeriod(&countdown_timer, 1000))
        {
            if (countdown_seconds > 0)
                countdown_seconds--;
            else
            {
                /* countdown done — safe stop */
                stopCar_MQTT();
                safe_stop_countdown = 0;
                /* signal main to turn engine off */
                extern volatile SystemState_t sys_state;
                sys_state = SYS_UNLOCKED;
                UART_Publish("davis/vehicle/cch_mode", "SAFE_STOP");
            }
        }
        return; /* don't process other timers during countdown */
    }

    /* ---- Skip timer logic if auto active ---- */
    if (auto_active) return;

    /* ---- Keypad inactivity check ---- */
    if (remote_source == REMOTE_OFF)
    {
        if ((now - keypad_last_active) >= CCH_KEYPAD_INACTIVITY_MS)
        {
            /* auto enable remote */
            remote_source      = REMOTE_AUTO;
            cch_level          = CCH_REMOTE;
            cch_warning_active = 1;
            cch_lcd_msg_index  = 0;
            ir_last_active     = now; /* reset IR timer */
            UART_Publish("davis/system/cch_level", "REMOTE");
            UART_Publish("davis/system/alert",     "Inactivity detected");
        }
    }

    /* ---- IR inactivity check (only if remote auto enabled) ---- */
    if (remote_source == REMOTE_AUTO)
    {
        if ((now - ir_last_active) >= CCH_IR_INACTIVITY_MS)
        {
            if (!waiting_for_auto_confirm)
            {
                /* prompt user */
                waiting_for_auto_confirm = 1;
                response_timer           = now;
                cch_lcd_msg_index        = 2;
                UART_Publish("davis/system/alert", "Inactivity again!");
            }
            else
            {
                /* check response timeout */
                if ((now - response_timer) >= CCH_RESPONSE_TIMEOUT_MS)
                    CCH_TriggerSafeStop();
            }
        }
    }

    /* publish every 2s */
    if (SysTick_CheckPeriod(&cch_publish_timer, 2000))
        CCH_Publish();
}



/* ============================================================
   PUBLIC — CCH_UpdateLCD
   Writes CCH warning to ENGINE ON Page 0 Row 1
   Only called when CCH is highest active warning
   ============================================================ */
void CCH_UpdateLCD(void)
{
    if (!cch_warning_active) return;

    LCD_SetCursor(1, 0);

    /* safe stop countdown */
    if (safe_stop_countdown)
    {
        LCD_SendString("NO RSPNS! SFE ST");
        LCD_SetCursor(1, 13);
        LCD_PrintNumber((int32_t)countdown_seconds);
        LCD_SendChar('s');
        return;
    }

    /* waiting for auto confirm */
    if (waiting_for_auto_confirm)
    {
        LCD_SendString("Press 9:Auto Mod");
        return;
    }

    /* inactivity messages — show based on state */
    if (remote_source == REMOTE_AUTO)
    {
        /* cycle between two messages every 2s */
        if (SysTick_CheckPeriod(&cch_msg_timer, 2000))
            cch_lcd_msg_index = !cch_lcd_msg_index;

        if (cch_lcd_msg_index == 0)
            LCD_SendString("INACTIVITY DETCTD");
        else
            LCD_SendString("TURNING REMOTE ON");
    }
}

/* ============================================================
   PUBLIC — CCH_GetLevel
   ============================================================ */
CCH_Level_t CCH_GetLevel(void)
{
    return cch_level;
}

/* ============================================================
   PUBLIC — CCH_IsRemoteActive
   ============================================================ */
uint8_t CCH_IsRemoteActive(void)
{
    return (remote_source != REMOTE_OFF);
}

/* ============================================================
   PUBLIC — CCH_IsAutoActive
   ============================================================ */
uint8_t CCH_IsAutoActive(void)
{
    return auto_active;
}

/* ============================================================
   PUBLIC — CCH_GetWarningPriority
   ============================================================ */
uint8_t CCH_GetWarningPriority(void)
{
    return cch_warning_active ? WARN_PRIORITY_CCH : WARN_PRIORITY_NONE;
}
