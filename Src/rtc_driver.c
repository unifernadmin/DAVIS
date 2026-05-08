#include "rtc_driver.h"

/* ---------- Global RTC struct ---------- */
RTC_Time_t rtc_time;

/* ---------- Internal state for non-blocking read ---------- */
static uint8_t rtc_buf[3];
static RTC_Time_t *rtc_time_ptr = 0;
static uint8_t rtc_state = 0;
volatile uint8_t rtc_pause = 0;


/* ---------- BCD → DEC ---------- */
static uint8_t BCD_To_Dec(uint8_t v)
{
    return ((v >> 4) * 10) + (v & 0x0F);
}
static uint8_t Dec_To_BCD(uint8_t v)
{
	return ((v / 10) << 4) | (v % 10);
}


/* ---------- Non-blocking read ---------- */
void RTC_ReadTime(RTC_Time_t *time)
{
    static uint8_t reg = 0x00;
    rtc_time_ptr = time;

    // --- RTC state machine ---
    if (rtc_state == 0 && I2C1Handle.State == I2C_STATE_IDLE)
    {
        I2C1Handle.pI2Cx->CR1 &= ~(1 << 9); // STOP disabled
        I2C_MasterTransmit_IT(&I2C1Handle, 0x68, &reg, 1);
        rtc_state = 1;
    }
    else if (rtc_state == 1 && I2C1Handle.State == I2C_STATE_DONE)
    {
        I2C1Handle.State = I2C_STATE_IDLE;
        I2C_MasterReceive_IT(&I2C1Handle, 0x68, rtc_buf, 3);
        rtc_state = 2;
    }
    else if (rtc_state == 2 && I2C1Handle.State == I2C_STATE_DONE)
    {
        rtc_time_ptr->sec  = BCD_To_Dec(rtc_buf[0] & 0x7F);
        rtc_time_ptr->min  = BCD_To_Dec(rtc_buf[1]);
        rtc_time_ptr->hour = BCD_To_Dec(rtc_buf[2] & 0x3F);

        I2C1Handle.State = I2C_STATE_IDLE;
        rtc_state = 0;

        // Print to LCD
        LCD_SetCursor(0, 0);
        LCD_SendChar((rtc_time_ptr->hour / 10) + '0');
        LCD_SendChar((rtc_time_ptr->hour % 10) + '0');
        LCD_SendChar(':');
        LCD_SendChar((rtc_time_ptr->min / 10) + '0');
        LCD_SendChar((rtc_time_ptr->min % 10) + '0');
        LCD_SendChar(':');
        LCD_SendChar((rtc_time_ptr->sec / 10) + '0');
        LCD_SendChar((rtc_time_ptr->sec % 10) + '0');
    }
}

/* ---------- Non-blocking set state ---------- */
static uint8_t rtc_set_state = 0;
static uint8_t rtc_set_buf[4];

void RTC_SetCurrentTime(RTC_Time_t *time)
{
    if (rtc_set_state == 0)  // Prepare buffer only once
    {
        rtc_set_buf[0] = 0x00;                   // start register
        rtc_set_buf[1] = Dec_To_BCD(time->sec);
        rtc_set_buf[2] = Dec_To_BCD(time->min);
        rtc_set_buf[3] = Dec_To_BCD(time->hour);
        rtc_set_state = 1;
    }
}

/* call this periodically in main or inside ReadTime */
void RTC_Handler(void)
{
    if (I2C_BusBusy) return;

    // Handle setting time
    if (rtc_set_state == 1)
    {
        if (I2C1Handle.State == I2C_STATE_IDLE)
        {
            I2C_MasterTransmit_IT(&I2C1Handle, 0x68, rtc_set_buf, 4);
            rtc_set_state = 2;
        }
    }
    else if (rtc_set_state == 2)
    {
        if (I2C1Handle.State == I2C_STATE_DONE)
        {
            I2C1Handle.State = I2C_STATE_IDLE;
            rtc_set_state = 0;  // done
        }
    }

    // Handle reading time
    RTC_ReadTime(&rtc_time);
}

void RTC_Pause(void)
{
    rtc_pause = 1;
    NVIC_DisableIRQ(IRQ_I2C1_EV);   // Disable I2C event interrupt
}

void RTC_Resume(void)
{
	NVIC_EnableIRQ(IRQ_I2C1_EV);   // Enable I2C event interrupt
    rtc_pause = 0;
}

