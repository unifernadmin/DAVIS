#include "main.h"

/* ============================================================
   GLOBAL VARIABLES
   ============================================================ */
volatile SystemState_t  sys_state            = SYS_LOCKED;
volatile uint8_t        obstacle_detected    = 0;
volatile uint16_t       obstacle_distance_cm = 0;
volatile uint8_t        headlight_on         = 0;

/* ============================================================
   LCD STATE MANAGER
   ============================================================ */
static uint32_t lcd_cycle_timer    = 0;
static uint8_t  lcd_cycle_index    = 0;
static uint32_t locked_blink_timer = 0;
static uint8_t  locked_blink_state = 0;

/* ============================================================
   CAN — RFID AUTH STATE
   ============================================================ */
static uint8_t rfid_granted = 0;

/* ============================================================
   LDR CONTROL
   ============================================================ */
static uint32_t ldr_check_timer     = 0;
static uint8_t  ldr_manual_override = 0;

/* ============================================================
   FORWARD DECLARATIONS
   ============================================================ */
static void System_Init(void);
static void UART_ProcessRx(void);
static void CAN_ProcessRFID(void);
static void Keypad_ProcessKey(char key);
static void LCD_Manager(void);
static void LCD_Locked_Update(void);
static void LCD_Unlocked_Update(void);
static void LCD_Engine_Update(void);
static void LDR_Update(void);
static void Telemetry_Update(void);

/* ============================================================
   SYSTEM INIT
   ============================================================ */
static void System_Init(void)
{
    RCC_EnableGPIO('A');
    RCC_EnableGPIO('B');
    RCC_EnableGPIO('C');
    RCC_EnableGPIO('D');
    RCC_EnableGPIO('E');

    SysTick_Init_1ms();

    /* USART2 */
    RCC_EnableUSART(2);
    GPIO_SetMode(GPIOA, 2, GPIO_AF);
    GPIO_SetMode(GPIOA, 3, GPIO_AF);
    AF_Set(GPIOA, 2, 7);
    AF_Set(GPIOA, 3, 7);
    USART_Init(USART2, 9600);
    NVIC_EnableIRQ(IRQ_USART2);

    /* I2C1 */
    RCC_EnableI2C1();
    GPIO_SetMode(GPIOB, 6, GPIO_AF);
    GPIO_SetMode(GPIOB, 7, GPIO_AF);
    AF_Set(GPIOB, 6, 4);
    AF_Set(GPIOB, 7, 4);
    I2C_Init(I2C1);
    NVIC_EnableIRQ(IRQ_I2C1_EV);
    NVIC_EnableIRQ(IRQ_I2C1_ER);
    NVIC_SetPriority(IRQ_I2C1_EV, 0, 0);

    /* SPI1 */
    RCC_EnableSPI1();
    GPIO_SetMode(GPIOA, 5, GPIO_AF);
    GPIO_SetMode(GPIOA, 6, GPIO_AF);
    GPIO_SetMode(GPIOA, 7, GPIO_AF);
    AF_Set(GPIOA, 5, 5);
    AF_Set(GPIOA, 6, 5);
    AF_Set(GPIOA, 7, 5);
    SPI_Init(SPI1, SPI_MODE_0, SPI_BAUD_DIV16);

    GPIO_SetMode(GPIOA, 1, GPIO_OUTPUT);
    GPIO_Write(GPIOA, 1, 1);

    BMP280_Init();
    LIS3DSH_Init();

    RCC_EnableADC1();
    ADC_Init(ADC1);
    Sensors_Init();

    RCC_EnableTIM(2);
    Timer_Init(TIM2, 1000000, 16000000);

    Keypad_Init();
    IR_Init();

    RCC_EnableCAN1();
    CAN1_GPIO_Init();
    CAN1_Init();
    NVIC_EnableIRQ(IRQ_CAN1_RX0);
    NVIC_SetPriority(IRQ_CAN1_RX0, 1, 0);

    LCD_Init();
    LCD_Clear();
    LCD_EXTI_Init(EXTI_FALLING_EDGE);
    NVIC_EnableIRQ(IRQ_EXTI1);
    LCD_SetPage(LCD_LOCKED_PAGE_MAIN);

    /* FIRST BOOT ONLY — comment after first flash */
    RTC_Time_t t = {10, 5, 30};
    RTC_SetCurrentTime(&t);
    /* END FIRST BOOT */

    /* FIRST BOOT ONLY — comment after first flash */
    uint8_t auth_uid[4] = {0x7E, 0x34, 0xF2, 0x05};
    EEPROM_WriteBuffer(EE_AUTHORIZED_UID, auth_uid, 4);
    /* END FIRST BOOT */

    PSC_Init();
    SCB_SetPriorityGrouping(SCB_PRIGROUP_2);
}

/* ============================================================
   UART RX PARSER
   ============================================================ */
static void UART_ProcessRx(void)
{
    char rx_buf[64];
    if (!USART_ReceiveString(USART2, rx_buf)) return;

    char *colon = strchr(rx_buf, ':');
    if (colon == NULL) return;

    *colon      = '\0';
    char *key   = rx_buf;
    char *value = colon + 1;

    if (strcmp(key, "OBSTACLE") == 0)
    {
        if (strcmp(value, "DETECTED") == 0)
        {
            obstacle_detected = 1;
            if (sys_state == SYS_ENGINE_ON)
                ATH_NotifyObstacle();
        }
        else
            obstacle_detected = 0;
    }
    else if (strcmp(key, "DISTANCE") == 0)
    {
        obstacle_distance_cm = (uint16_t)atoi(value);
    }
    else if (strcmp(key, "RFID") == 0)
    {
        if (strcmp(value, "GRANTED") == 0)
            rfid_granted = 1;
        else
        {
            rfid_granted = 0;
            RTC_ReadTime(&rtc_time);
            EEPROM_IncrementFailCount(&rtc_time);
            UART_Publish("davis/dashboard/rfid_status", "DENIED");
        }
    }
}

/* ============================================================
   CAN — RFID VALIDATION
   ============================================================ */
static void CAN_ProcessRFID(void)
{
    if (!CAN1_MessagePending()) return;

    CAN_RxMsg_t rxMsg;
    CAN1_Receive(&rxMsg);

    if (rxMsg.id != 0x321) return;

    uint8_t auth_uid[4];
    RTC_Pause();
    EEPROM_ReadBuffer(EE_AUTHORIZED_UID, auth_uid, 4);
    RTC_Resume();

    uint8_t match = 1;
    for (uint8_t i = 0; i < 4; i++)
    {
        if (rxMsg.data[i] != auth_uid[i])
        {
            match = 0;
            break;
        }
    }

    if (match && sys_state == SYS_LOCKED)
    {
        rfid_granted = 1;
        sys_state    = SYS_UNLOCKED;

        PSC_Run();

        UART_Publish("davis/system/state",          "UNLOCKED");
        UART_Publish("davis/dashboard/rfid_status", "GRANTED");

        LCD_SetPage(LCD_UNLOCK_PAGE_MAIN);
        Buzzer_Beep(100);
    }
    else
    {
        rfid_granted = 0;
        RTC_ReadTime(&rtc_time);
        EEPROM_IncrementFailCount(&rtc_time);
        UART_Publish("davis/dashboard/rfid_status", "DENIED");

        LCD_SetCursor(1, 0);
        LCD_SendString("Access Denied!! ");
        Buzzer_Beep(1000);
    }
}

/* ============================================================
   KEYPAD HANDLER
   ============================================================ */
static void Keypad_ProcessKey(char key)
{
    if (key == 0) return;

    switch (key)
    {
        case '2':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "FORWARD");
                CCH_NotifyKeypad();
            }
            break;

        case '8':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "BACKWARD");
                CCH_NotifyKeypad();
            }
            break;

        case '4':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "LEFT");
                CCH_NotifyKeypad();
            }
            break;

        case '6':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "RIGHT");
                CCH_NotifyKeypad();
            }
            break;

        case '5':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "STOP");
                CCH_NotifyKeypad();
            }
            break;

        case '7':
            if (sys_state == SYS_UNLOCKED)
            {
                if (PSC_GetResult() == PSC_BLOCK) break;
                if (!PSC_IsWarmupDone()) break;

                sys_state = SYS_ENGINE_ON;

                RTC_ReadTime(&rtc_time);
                EEPROM_SaveStartTime(&rtc_time);
                EEPROM_IncrementStartCount();

                RGL_Init();
                CCH_Init();
                ATH_Init();

                LCD_Clear();
                LCD_SetPage(LCD_ENGINE_PAGE_MAIN);

                UART_Publish("davis/system/state", "ENGINE_ON");
                UART_PublishInt("davis/engine/start_count",
                                (int)EEPROM_GetStartCount());

                /* publish last start time using LCD API style */
                UART_Publish("davis/engine/last_start", "SEE_RTC");

                Buzzer_Beep(200);
            }
            break;

        case '9':
            if (sys_state == SYS_ENGINE_ON)
                CCH_ConfirmAuto();
            break;

        case 'A':
            if (sys_state == SYS_ENGINE_ON)
                ATH_Toggle();
            break;

        case 'B':
        {
            float ldr = Sensors_GetLDR();
            if (headlight_on)
            {
                headlight_on        = 0;
                ldr_manual_override = 1;
                UART_Publish("davis/vehicle/led", "OFF");
                if (ldr < LDR_NIGHT_THRESHOLD)
                    UART_Publish("davis/system/alert", "LED off at night!");
            }
            else
            {
                headlight_on        = 1;
                ldr_manual_override = 1;
                UART_Publish("davis/vehicle/led", "ON");
                if (ldr >= LDR_NIGHT_THRESHOLD)
                {
                    LCD_SetCursor(1, 0);
                    LCD_SendString("Day!Keep LED ON?");
                }
            }
            break;
        }

        case 'C':
            if (sys_state == SYS_ENGINE_ON)
                CCH_CycleMode();
            break;

        case 'D':
            if (sys_state == SYS_ENGINE_ON)
            {
                sys_state = SYS_UNLOCKED;
                UART_Publish("davis/vehicle/move", "STOP");
                RTC_ReadTime(&rtc_time);
                EEPROM_SaveLockedTime(&rtc_time);
                LCD_Clear();
                LCD_SetPage(LCD_UNLOCK_PAGE_MAIN);
                UART_Publish("davis/system/state", "UNLOCKED");
                Buzzer_Beep(300);
            }
            break;

        case '#':
            if (sys_state == SYS_UNLOCKED)
            {
                sys_state = SYS_LOCKED;
                RTC_ReadTime(&rtc_time);
                EEPROM_SaveLockedTime(&rtc_time);
                headlight_on        = 0;
                ldr_manual_override = 0;
                UART_Publish("davis/vehicle/led", "OFF");
                LCD_Clear();
                LCD_SetPage(LCD_LOCKED_PAGE_MAIN);
                UART_Publish("davis/system/state", "LOCKED");
                Buzzer_Beep(200);
            }
            break;

        case '*':
            if (sys_state == SYS_UNLOCKED)
            {
                LCD_Clear();
                PSC_Run();
                LCD_SetPage(LCD_UNLOCK_PAGE_MAIN);
            }
            break;

        case '1':
            if (sys_state == SYS_ENGINE_ON)
            {
                UART_Publish("davis/vehicle/move", "STOP");
                UART_Publish("davis/system/alert", "EMERGENCY STOP!");
                Buzzer_Beep(500);
            }
            break;

        case '3':
            Buzzer_Beep(200);
            SysTick_DelayMs(300);
            SCB_SystemReset();
            break;

        case '0':
            if (sys_state != SYS_ENGINE_ON)
            {
                RTC_Pause();
                EEPROM_WriteByte(EE_ENGINE_START_COUNT,     0);
                EEPROM_WriteByte(EE_ENGINE_START_COUNT + 1, 0);
                RTC_Resume();
                UART_PublishInt("davis/engine/start_count", 0);
                LCD_SetCursor(1, 0);
                LCD_SendString("Start cnt reset ");
                Buzzer_Beep(100);
            }
            break;

        default:
            break;
    }
}

/* ============================================================
   LDR UPDATE
   ============================================================ */
static void LDR_Update(void)
{
    if (!SysTick_CheckPeriod(&ldr_check_timer, 1000)) return;

    float ldr = Sensors_GetLDR();

    if (!ldr_manual_override)
    {
        if (ldr < LDR_NIGHT_THRESHOLD && !headlight_on)
        {
            headlight_on = 1;
            UART_Publish("davis/vehicle/led", "ON");
        }
        else if (ldr >= LDR_NIGHT_THRESHOLD && headlight_on)
        {
            headlight_on = 0;
            UART_Publish("davis/vehicle/led", "OFF");
        }
    }

    UART_Publish("davis/telemetry/ldr",
                 ldr < LDR_NIGHT_THRESHOLD ? "NIGHT" : "DAY");
}

/* ============================================================
   TELEMETRY UPDATE
   ============================================================ */
static uint32_t telem_timer = 0;
static void Telemetry_Update(void)
{
    if (!SysTick_CheckPeriod(&telem_timer, 2000)) return;

    UART_PublishFloat("davis/telemetry/fuel",        PSC_GetFuelLiters());
    UART_PublishFloat("davis/telemetry/temperature", BMP280_GetTemperature());
    UART_PublishFloat("davis/telemetry/pressure",    BMP280_GetPressure());
    UART_PublishFloat("davis/telemetry/smoke",       Sensors_GetSmoke());
}

/* ============================================================
   LCD — LOCKED
   ============================================================ */
static void LCD_Locked_Update(void)
{
    uint8_t page = LCD_GetPage();

    if (page == LCD_LOCKED_PAGE_MAIN)
    {
        /* row 0 — RTC handles time */
        if (SysTick_CheckPeriod(&locked_blink_timer, 500))
            locked_blink_state = !locked_blink_state;

        LCD_SetCursor(1, 0);
        if (locked_blink_state)
            LCD_SendString("Scan RFID Card  ");
        else
            LCD_SendString("                ");
    }
    else if (page == LCD_LOCKED_PAGE_TIMES)
    {
        uint8_t lhh, lmm, lss, fhh, fmm, fss;
        EEPROM_LoadLockedTime(&lhh, &lmm, &lss);
        EEPROM_LoadFailTime(&fhh, &fmm, &fss);

        /* row 2 — LASTLCK HH:MM:SS */
        LCD_SetCursor(2, 0);
        LCD_SendString("LASTLCK ");
        LCD_PrintNumber(lhh); LCD_SendChar(':');
        LCD_PrintNumber(lmm); LCD_SendChar(':');
        LCD_PrintNumber(lss);

        /* row 3 — LASTFLD HH:MM:SS */
        LCD_SetCursor(3, 0);
        LCD_SendString("LASTFLD ");
        LCD_PrintNumber(fhh); LCD_SendChar(':');
        LCD_PrintNumber(fmm); LCD_SendChar(':');
        LCD_PrintNumber(fss);
    }
    else if (page == LCD_LOCKED_PAGE_INFO)
    {
        /* row 4 — fail count */
        LCD_SetCursor(4, 0);
        LCD_SendString("FAIL ATMPT CNT:");
        LCD_PrintNumber(EEPROM_GetFailCount());

        /* row 5 — version */
        LCD_SetCursor(5, 0);
        LCD_SendString("DAVIS v1.0  2026");
    }
}

/* ============================================================
   LCD — UNLOCKED
   ============================================================ */
static void LCD_Unlocked_Update(void)
{
    uint8_t page = LCD_GetPage();

    if (page == LCD_UNLOCK_PAGE_MAIN)
    {
        /* row 0 — RTC handles time */
        /* row 1 — PSC blink/cycle */
        PSC_UpdateLCD();
    }
    else if (page == LCD_UNLOCK_PAGE_SENSOR)
    {
        /* row 2 — fuel + temp */
        LCD_SetCursor(2, 0);
        LCD_SendString("Fuel:");
        LCD_PrintFloat(PSC_GetFuelLiters());
        LCD_SendString("L Tmp:");
        LCD_PrintFloat(BMP280_GetTemperature());
        LCD_SendChar('C');

        /* row 3 — smoke + pressure */
        LCD_SetCursor(3, 0);
        float smoke = Sensors_GetSmoke();
        LCD_SendString(smoke > PSC_SMOKE_THRESHOLD ? "Smk:WARN" : "Smk:OK  ");
        LCD_SendString(" Prs:");
        LCD_PrintFloat(BMP280_GetPressure());
    }
    else if (page == LCD_UNLOCK_PAGE_STATUS)
    {
        float fwd  = LIS3DSH_GetForwardTilt();
        float side = LIS3DSH_GetSideTilt();

        /* row 4 — tilt */
        LCD_SetCursor(4, 0);
        if      (fwd  >  PSC_TILT_THRESHOLD) LCD_SendString("Tilt:DOWNHILL   ");
        else if (fwd  < -PSC_TILT_THRESHOLD) LCD_SendString("Tilt:UPHILL     ");
        else if (side >  PSC_TILT_THRESHOLD) LCD_SendString("Tilt:LEAN LEFT  ");
        else if (side < -PSC_TILT_THRESHOLD) LCD_SendString("Tilt:LEAN RIGHT ");
        else                                 LCD_SendString("Tilt:FLAT STABLE");

        /* row 5 — LDR + start count */
        LCD_SetCursor(5, 0);
        float ldr = Sensors_GetLDR();
        LCD_SendString("LDR:");
        LCD_SendString(ldr < LDR_NIGHT_THRESHOLD ? "NGT" : "DAY");
        LCD_SendString(" STARTS:");
        LCD_PrintNumber((int32_t)EEPROM_GetStartCount());
    }
}

/* ============================================================
   LCD — ENGINE ON
   ============================================================ */
static void LCD_Engine_Update(void)
{
    uint8_t page = LCD_GetPage();

    if (page == LCD_ENGINE_PAGE_MAIN)
    {
        /* row 0 — RTC handles time */

        /* row 1 — priority warning or cycling status */
        uint8_t tilt_warn = RGL_IsGearBlocked();
        uint8_t cch_warn  = CCH_GetWarningPriority();

        if (tilt_warn)
            RGL_UpdateLCD();
        else if (cch_warn)
            CCH_UpdateLCD();
        else
        {
            if (SysTick_CheckPeriod(&lcd_cycle_timer, 2000))
            {
                lcd_cycle_index++;
                if (lcd_cycle_index >= 3) lcd_cycle_index = 0;
            }

            LCD_SetCursor(1, 0);
            switch (lcd_cycle_index)
            {
                case 0:
                    ATH_UpdateLCD();
                    break;

                case 1:
                    LCD_SendString("CCH:");
                    switch (CCH_GetLevel())
                    {
                        case CCH_REMOTE:    LCD_SendString("RMT"); break;
                        case CCH_AUTO:      LCD_SendString("AUT"); break;
                        case CCH_SAFE_STOP: LCD_SendString("STP"); break;
                        default:            LCD_SendString("MAN"); break;
                    }
                    LCD_SendString("     Hd:");
                    LCD_SendString(headlight_on ? "ON " : "OFF");
                    break;

                case 2:
                    LCD_SendString("Fuel:");
                    LCD_PrintFloat(PSC_GetFuelLiters());
                    LCD_SendString("L Tmp:");
                    LCD_PrintFloat(BMP280_GetTemperature());
                    LCD_SendChar('C');
                    break;
            }
        }
    }
    else if (page == LCD_ENGINE_PAGE_INFO)
    {
        /* row 2 — mode + headlight */
        LCD_SetCursor(2, 0);
        LCD_SendString("Mode:");
        switch (CCH_GetLevel())
        {
            case CCH_REMOTE:    LCD_SendString("REMOTE "); break;
            case CCH_AUTO:      LCD_SendString("AUTO   "); break;
            case CCH_SAFE_STOP: LCD_SendString("SFE STP"); break;
            default:            LCD_SendString("MANUAL "); break;
        }
        LCD_SendString(" Hd:");
        LCD_SendString(headlight_on ? "ON " : "OFF");

        /* row 3 — current gear */
        LCD_SetCursor(3, 0);
        LCD_SendString("Gear:");
        LCD_SendString(Gear_ToString(RGL_GetAllowedGear()));
        LCD_SendString("           ");
    }
    else if (page == LCD_ENGINE_PAGE_SENSOR)
    {
        /* row 4 — fuel + pressure */
        LCD_SetCursor(4, 0);
        LCD_SendString("Fuel:");
        LCD_PrintFloat(PSC_GetFuelLiters());
        LCD_SendString("L Prs:");
        LCD_PrintFloat(BMP280_GetPressure());

        /* row 5 — temp + LDR */
        LCD_SetCursor(5, 0);
        LCD_SendString("Tmp:");
        LCD_PrintFloat(BMP280_GetTemperature());
        LCD_SendString("C LDR:");
        float ldr = Sensors_GetLDR();
        LCD_SendString(ldr < LDR_NIGHT_THRESHOLD ? "NGHT" : "DAY ");
    }
}

/* ============================================================
   LCD MANAGER
   ============================================================ */
static void LCD_Manager(void)
{
    switch (sys_state)
    {
        case SYS_LOCKED:    LCD_Locked_Update();   break;
        case SYS_UNLOCKED:  LCD_Unlocked_Update(); break;
        case SYS_ENGINE_ON: LCD_Engine_Update();   break;
    }
}

/* ============================================================
   MAIN
   ============================================================ */
int main(void)
{
    System_Init();

    LCD_SetCursor(0, 0);
    LCD_SendString("DAVIS v1.0      ");
    LCD_SetCursor(1, 0);
    LCD_SendString("Initializing... ");
    SysTick_DelayMs(1000);
    LCD_Clear();
    LCD_SetPage(0);

    UART_Publish("davis/system/state", "LOCKED");

    while (1)
    {
    	LCD_Process();
        RTC_Handler();

        UART_ProcessRx();

        if (sys_state == SYS_LOCKED)
            CAN_ProcessRFID();

        char key = Keypad_GetKey();
        Keypad_ProcessKey(key);

        LDR_Update();

        if (sys_state == SYS_ENGINE_ON)
        {
            RGL_Update();
            CCH_Update();
            ATH_Update();
            Telemetry_Update();
        }

        LCD_Manager();
    }
}
