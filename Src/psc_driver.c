#include "psc_driver.h"
#include "main.h"
#include <stdio.h>

/* ============================================================
   PRIVATE STATE
   ============================================================ */
static PSC_Flags_t  psc_flags;
static PSC_Result_t psc_result;
static float        psc_fuel_liters;

/* cached sensor readings */
static float psc_smoke;
static float psc_temp;
static float psc_fuel_raw;
static float psc_ldr;
static float psc_fwd_tilt;
static float psc_side_tilt;

/* warmup */
static uint32_t psc_warmup_start = 0;
static uint8_t  psc_warmup_done  = 0;

/* LCD blink state */
static uint32_t psc_blink_timer  = 0;
static uint8_t  psc_blink_state  = 0;

/* warning cycle for PSC_WARNING */
static uint32_t psc_cycle_timer  = 0;
static uint8_t  psc_cycle_index  = 0;

/* ============================================================
   UART HELPERS
   Defined here — used by all feature drivers
   ============================================================ */
void UART_Publish(const char *topic, const char *payload)
{
    USART_SendString(ESP_UART, (char*)topic);
    USART_SendChar(ESP_UART, ':');
    USART_SendString(ESP_UART, (char*)payload);
    USART_SendChar(ESP_UART, '\n');
}

void UART_PublishFloat(const char *topic, float value)
{
    char buf[16];
    int32_t whole = (int32_t)value;
    int32_t frac  = (int32_t)((value - (float)whole) * 100.0f);
    if (frac < 0) frac = -frac;
    snprintf(buf, sizeof(buf), "%ld.%02ld", (long)whole, (long)frac);
    UART_Publish(topic, buf);
}

void UART_PublishInt(const char *topic, int value)
{
    char buf[12];
    snprintf(buf, sizeof(buf), "%d", value);
    UART_Publish(topic, buf);
}

/* ============================================================
   EEPROM HELPERS
   Defined here — used by all feature drivers
   ============================================================ */
void EEPROM_SaveLockedTime(RTC_Time_t *t)
{
    RTC_Pause();
    EEPROM_WriteByte(EE_LAST_LOCKED_TIME,     t->hour);
    EEPROM_WriteByte(EE_LAST_LOCKED_TIME + 1, t->min);
    EEPROM_WriteByte(EE_LAST_LOCKED_TIME + 2, t->sec);
    RTC_Resume();
}

void EEPROM_LoadLockedTime(uint8_t *hh, uint8_t *mm, uint8_t *ss)
{
    RTC_Pause();
    *hh = EEPROM_ReadByte(EE_LAST_LOCKED_TIME);
    *mm = EEPROM_ReadByte(EE_LAST_LOCKED_TIME + 1);
    *ss = EEPROM_ReadByte(EE_LAST_LOCKED_TIME + 2);
    RTC_Resume();
}

void EEPROM_SaveStartTime(RTC_Time_t *t)
{
    RTC_Pause();
    EEPROM_WriteByte(EE_LAST_START_TIME,     t->hour);
    EEPROM_WriteByte(EE_LAST_START_TIME + 1, t->min);
    EEPROM_WriteByte(EE_LAST_START_TIME + 2, t->sec);
    RTC_Resume();
}

void EEPROM_LogEvent(uint8_t reason_code, RTC_Time_t *t)
{
    RTC_Pause();
    uint8_t idx = EEPROM_ReadByte(EE_EVENT_LOG_BASE);
    if (idx >= 5) idx = 0;
    uint16_t addr = EE_EVENT_LOG_BASE + 1 + (idx * 6);
    EEPROM_WriteByte(addr,     reason_code);
    EEPROM_WriteByte(addr + 1, t->hour);
    EEPROM_WriteByte(addr + 2, t->min);
    EEPROM_WriteByte(addr + 3, t->sec);
    EEPROM_WriteByte(addr + 4, 0xFF);
    EEPROM_WriteByte(addr + 5, 0xFF);
    idx++;
    EEPROM_WriteByte(EE_EVENT_LOG_BASE, idx);
    RTC_Resume();
}

void EEPROM_IncrementStartCount(void)
{
    RTC_Pause();
    uint8_t  lo    = EEPROM_ReadByte(EE_ENGINE_START_COUNT);
    uint8_t  hi    = EEPROM_ReadByte(EE_ENGINE_START_COUNT + 1);
    uint16_t count = (uint16_t)((hi << 8) | lo);
    count++;
    EEPROM_WriteByte(EE_ENGINE_START_COUNT,     (uint8_t)(count & 0xFF));
    EEPROM_WriteByte(EE_ENGINE_START_COUNT + 1, (uint8_t)(count >> 8));
    RTC_Resume();
}

uint16_t EEPROM_GetStartCount(void)
{
    RTC_Pause();
    uint8_t lo = EEPROM_ReadByte(EE_ENGINE_START_COUNT);
    uint8_t hi = EEPROM_ReadByte(EE_ENGINE_START_COUNT + 1);
    RTC_Resume();
    return (uint16_t)((hi << 8) | lo);
}

void EEPROM_IncrementFailCount(RTC_Time_t *t)
{
    RTC_Pause();
    uint8_t count = EEPROM_ReadByte(EE_FAILED_ATTEMPTS);
    if (count < 255) count++;
    EEPROM_WriteByte(EE_FAILED_ATTEMPTS, count);
    EEPROM_WriteByte(EE_LAST_FAIL_TIME,     t->hour);
    EEPROM_WriteByte(EE_LAST_FAIL_TIME + 1, t->min);
    EEPROM_WriteByte(EE_LAST_FAIL_TIME + 2, t->sec);
    RTC_Resume();
}

uint8_t EEPROM_GetFailCount(void)
{
    RTC_Pause();
    uint8_t count = EEPROM_ReadByte(EE_FAILED_ATTEMPTS);
    RTC_Resume();
    return count;
}

void EEPROM_LoadFailTime(uint8_t *hh, uint8_t *mm, uint8_t *ss)
{
    RTC_Pause();
    *hh = EEPROM_ReadByte(EE_LAST_FAIL_TIME);
    *mm = EEPROM_ReadByte(EE_LAST_FAIL_TIME + 1);
    *ss = EEPROM_ReadByte(EE_LAST_FAIL_TIME + 2);
    RTC_Resume();
}

/* ============================================================
   PRIVATE — FUEL MAPPING
   Raw % (11-85) → Liters (0.1 - 10.0)
   ============================================================ */
static float PSC_MapFuelToLiters(float raw)
{
    if (raw < PSC_FUEL_RAW_MIN) return 0.0f;
    if (raw > PSC_FUEL_RAW_MAX) return PSC_FUEL_LITER_MAX;
    return ((raw - PSC_FUEL_RAW_MIN) /
            (PSC_FUEL_RAW_MAX - PSC_FUEL_RAW_MIN)) *
            PSC_FUEL_LITER_MAX;
}

/* ============================================================
   PRIVATE — READ ALL SENSORS
   ============================================================ */
static void PSC_ReadSensors(void)
{
    psc_smoke     = Sensors_GetSmoke();
    psc_temp      = BMP280_GetTemperature();
    psc_fuel_raw  = Sensors_GetFuel();
    psc_ldr       = Sensors_GetLDR();
    psc_fwd_tilt  = LIS3DSH_GetForwardTilt();
    psc_side_tilt = LIS3DSH_GetSideTilt();
    psc_fuel_liters = PSC_MapFuelToLiters(psc_fuel_raw);
}

/* ============================================================
   PRIVATE — EVALUATE CONDITIONS
   ============================================================ */
static void PSC_Evaluate(void)
{
    psc_flags.obstacle_block   = 0;
    psc_flags.smoke_temp_block = 0;
    psc_flags.smoke_warn       = 0;
    psc_flags.fuel_warn        = 0;
    psc_flags.ldr_warn         = 0;
    psc_flags.tilt_warn        = 0;

    /* BLOCK 1: obstacle */
    if (obstacle_detected &&
        obstacle_distance_cm > 0 &&
        obstacle_distance_cm <= PSC_OBSTACLE_CM)
        psc_flags.obstacle_block = 1;

    /* smoke checks only after warmup */
    if (psc_warmup_done)
    {
        if (psc_smoke > PSC_SMOKE_THRESHOLD &&
            psc_temp  > PSC_TEMP_THRESHOLD)
            psc_flags.smoke_temp_block = 1;
        else if (psc_smoke > PSC_SMOKE_THRESHOLD)
            psc_flags.smoke_warn = 1;
    }

    /* fuel */
    if (psc_fuel_liters < PSC_FUEL_LOW_LITERS)
        psc_flags.fuel_warn = 1;

    /* LDR night */
    if (psc_ldr < PSC_LDR_NIGHT_THRESHOLD)
        psc_flags.ldr_warn = 1;

    /* tilt — both axes */
    float fwd_abs  = psc_fwd_tilt  < 0 ? -psc_fwd_tilt  : psc_fwd_tilt;
    float side_abs = psc_side_tilt < 0 ? -psc_side_tilt : psc_side_tilt;
    if (fwd_abs > PSC_TILT_THRESHOLD || side_abs > PSC_TILT_THRESHOLD)
        psc_flags.tilt_warn = 1;

    /* overall result */
    if (psc_flags.obstacle_block || psc_flags.smoke_temp_block)
        psc_result = PSC_BLOCK;
    else if (psc_flags.smoke_warn || psc_flags.fuel_warn ||
             psc_flags.ldr_warn   || psc_flags.tilt_warn)
        psc_result = PSC_WARNING;
    else
        psc_result = PSC_ALLOW;
}

/* ============================================================
   PRIVATE — LOG TO EEPROM
   ============================================================ */
static void PSC_LogToEEPROM(void)
{
    RTC_ReadTime(&rtc_time);
    if (psc_flags.obstacle_block)
    {
        EEPROM_WriteByte(EE_PSC_BLOCK_REASON, PSC_REASON_OBSTACLE);
        EEPROM_LogEvent(PSC_REASON_OBSTACLE, &rtc_time);
    }
    else if (psc_flags.smoke_temp_block)
    {
        EEPROM_WriteByte(EE_PSC_BLOCK_REASON, PSC_REASON_SMOKE_TEMP);
        EEPROM_LogEvent(PSC_REASON_SMOKE_TEMP, &rtc_time);
    }
    else
        EEPROM_WriteByte(EE_PSC_BLOCK_REASON, PSC_REASON_NONE);
}

/* ============================================================
   PRIVATE — PUBLISH TELEMETRY
   ============================================================ */
static void PSC_PublishTelemetry(void)
{
    /* smoke */
    UART_PublishFloat("davis/telemetry/smoke", psc_smoke);

    /* fuel in liters */
    UART_PublishFloat("davis/telemetry/fuel", psc_fuel_liters);

    /* temperature */
    UART_PublishFloat("davis/telemetry/temperature", psc_temp);

    /* pressure — dashboard display only, not used in PSC logic */
    UART_PublishFloat("davis/telemetry/pressure", BMP280_GetPressure());

    /* LDR */
    UART_Publish("davis/telemetry/ldr",
                 psc_ldr < PSC_LDR_NIGHT_THRESHOLD ? "NIGHT" : "DAY");

    /* forward tilt */
    if      (psc_fwd_tilt >  PSC_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_forward", "DOWNHILL");
    else if (psc_fwd_tilt < -PSC_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_forward", "UPHILL");
    else
        UART_Publish("davis/telemetry/tilt_forward", "FLAT");

    /* side tilt */
    if      (psc_side_tilt >  PSC_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_side", "LEAN LEFT");
    else if (psc_side_tilt < -PSC_TILT_THRESHOLD)
        UART_Publish("davis/telemetry/tilt_side", "LEAN RIGHT");
    else
        UART_Publish("davis/telemetry/tilt_side", "STABLE");

    /* engine start count */
    UART_PublishInt("davis/engine/start_count",
                    (int)EEPROM_GetStartCount());

    /* PSC result */
    if (psc_result == PSC_BLOCK)
    {
        if (psc_flags.obstacle_block)
            UART_Publish("davis/system/psc_result", "BLOCKED:OBSTACLE");
        else
            UART_Publish("davis/system/psc_result", "BLOCKED:SMOKE_TEMP");
    }
    else if (psc_result == PSC_WARNING)
        UART_Publish("davis/system/psc_result", "WARNING");
    else
        UART_Publish("davis/system/psc_result", "ALLOWED");
}

/* ============================================================
   PRIVATE — BUILD WARNING CYCLE ARRAY
   Returns number of active warnings
   ============================================================ */
static uint8_t PSC_BuildWarningList(const char *warnings[], uint8_t max)
{
    uint8_t count = 0;
    if (count < max && psc_flags.smoke_warn)
        warnings[count++] = "Check eng smoke!";
    if (count < max && psc_flags.fuel_warn)
        warnings[count++] = "Low fuel! <2L   ";
    if (count < max && psc_flags.ldr_warn)
        warnings[count++] = "Night:Check LED!";
    if (count < max && psc_flags.tilt_warn)
        warnings[count++] = "Vehicle tilted! ";
    return count;
}

/* ============================================================
   PRIVATE — WRITE UNLOCKED PAGE 0 ROW 1
   Called from PSC_UpdateLCD — handles blink + cycle
   ============================================================ */
static void PSC_UpdateRow1(void)
{
    uint32_t now = SysTick_GetTime();

    if (psc_result == PSC_BLOCK)
    {
        /* fast blink — 300ms period */
        if (SysTick_CheckPeriod(&psc_blink_timer, 300))
            psc_blink_state = !psc_blink_state;

        LCD_SetCursor(1, 0);
        if (psc_blink_state)
        {
            if (psc_flags.obstacle_block)
                LCD_SendString("Obstacle! BLOCK!");
            else
                LCD_SendString("Engine! BLOCK!  ");
        }
        else
            LCD_SendString("                ");

        /* buzzer pattern for block */
        Buzzer_Beep(50);
    }
    else if (psc_result == PSC_WARNING)
    {
        /* cycle warnings every 2s */
        const char *warnings[4];
        uint8_t count = PSC_BuildWarningList(warnings, 4);

        if (count > 0)
        {
            if (SysTick_CheckPeriod(&psc_cycle_timer, 2000))
            {
                psc_cycle_index++;
                if (psc_cycle_index >= count)
                    psc_cycle_index = 0;
            }
            LCD_SetCursor(1, 0);
            LCD_SendString(warnings[psc_cycle_index]);
        }
    }
    else
    {
        /* PSC_ALLOW — slow blink "Press 7 to Start" — 500ms */
        if (SysTick_CheckPeriod(&psc_blink_timer, 500))
            psc_blink_state = !psc_blink_state;

        LCD_SetCursor(1, 0);
        if (psc_blink_state)
            LCD_SendString("Press 7 to Start");
        else
            LCD_SendString("                ");
    }
}

/* ============================================================
   PUBLIC — PSC_Init
   Call once at boot
   ============================================================ */
void PSC_Init(void)
{
    psc_warmup_start = SysTick_GetTime();
    psc_warmup_done  = 0;
    psc_result       = PSC_BLOCK; /* block until warmup done */
    psc_blink_state  = 0;
    psc_blink_timer  = 0;
    psc_cycle_timer  = 0;
    psc_cycle_index  = 0;
}

/* ============================================================
   PUBLIC — PSC_IsWarmupDone
   ============================================================ */
uint8_t PSC_IsWarmupDone(void)
{
    if (!psc_warmup_done)
    {
        if ((SysTick_GetTime() - psc_warmup_start) >= PSC_SMOKE_WARMUP_MS)
            psc_warmup_done = 1;
    }
    return psc_warmup_done;
}

/* ============================================================
   PUBLIC — PSC_Run
   Call once on UNLOCKED state entry
   ============================================================ */
PSC_Result_t PSC_Run(void)
{
    /* check warmup */
    PSC_IsWarmupDone();

    /* read sensors */
    PSC_ReadSensors();

    /* evaluate */
    PSC_Evaluate();

    /* log to EEPROM */
    PSC_LogToEEPROM();

    /* write static LCD pages 1 and 2 — page 0 row1 handled by UpdateLCD */

    /* Page 1 — sensor data */
    LCD_SetCursor(2, 0);
    LCD_SendString("Fuel:");
    LCD_PrintFloat(psc_fuel_liters);
    LCD_SendString("L Tmp:");
    LCD_PrintFloat(psc_temp);
    LCD_SendChar('C');

    LCD_SetCursor(3, 0);
    LCD_SendString("Smk:");
    if (psc_flags.smoke_warn || psc_flags.smoke_temp_block)
        LCD_SendString("WARN");
    else
        LCD_SendString("OK  ");
    LCD_SendString(" Prs:");
    LCD_PrintFloat(BMP280_GetPressure());

    /* Page 2 — tilt + LDR + start count */
    LCD_SetCursor(4, 0);
    if      (psc_fwd_tilt >  PSC_TILT_THRESHOLD) LCD_SendString("Tilt:DOWNHILL   ");
    else if (psc_fwd_tilt < -PSC_TILT_THRESHOLD) LCD_SendString("Tilt:UPHILL     ");
    else if (psc_side_tilt > PSC_TILT_THRESHOLD)  LCD_SendString("Tilt:LEAN LEFT  ");
    else if (psc_side_tilt <-PSC_TILT_THRESHOLD)  LCD_SendString("Tilt:LEAN RIGHT ");
    else                                           LCD_SendString("Tilt:FLAT STABLE");

    LCD_SetCursor(5, 0);
    LCD_SendString("LDR:");
    LCD_SendString(psc_ldr < PSC_LDR_NIGHT_THRESHOLD ? "NGT" : "DAY");
    LCD_SendString(" STARTS:");
    LCD_PrintNumber((int32_t)EEPROM_GetStartCount());

    /* publish telemetry */
    PSC_PublishTelemetry();

    /* reset blink/cycle for fresh display */
    psc_blink_timer = SysTick_GetTime();
    psc_cycle_timer = SysTick_GetTime();
    psc_cycle_index = 0;

    return psc_result;
}

/* ============================================================
   PUBLIC — PSC_UpdateLCD
   Call every main loop iteration in UNLOCKED state
   Handles row 1 blink and warning cycle — no delays
   ============================================================ */
void PSC_UpdateLCD(void)
{
    PSC_UpdateRow1();
}

/* ============================================================
   PUBLIC — PSC_GetResult
   ============================================================ */
PSC_Result_t PSC_GetResult(void)
{
    return psc_result;
}

/* ============================================================
   PUBLIC — PSC_GetFlags
   ============================================================ */
PSC_Flags_t* PSC_GetFlags(void)
{
    return &psc_flags;
}

/* ============================================================
   PUBLIC — PSC_GetFuelLiters
   ============================================================ */
float PSC_GetFuelLiters(void)
{
    return psc_fuel_liters;
}
