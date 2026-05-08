#include "systick_driver.h"

/* global millisecond counter */
static volatile uint32_t systick_time = 0;

/* ---------- Initialize SysTick for 1 ms ---------- */
void SysTick_Init_1ms(void)
{
    SYSTICK->RVR = 16000 - 1;           // 16 MHz CPU → 1 ms
    SYSTICK->CVR = 0;                   // reset counter
    SYSTICK->CSR.bit.CLKSOURCE = 1;     // use CPU clock
    SYSTICK->CSR.bit.TICKINT = 1;       // enable interrupt
    SYSTICK->CSR.bit.ENABLE = 1;        // start counter
}

/* ---------- ISR: called every 1 ms ---------- */
void SysTick_Handler(void)
{
    systick_time++;
}

/* ---------- Non-blocking: get current time in ms ---------- */
uint32_t SysTick_GetTime(void)
{
    return systick_time;
}

/* ---------- Blocking delay ---------- */
void SysTick_DelayMs(uint32_t ms)
{
    uint32_t start = SysTick_GetTime();
    while ((SysTick_GetTime() - start) < ms);
}

/* ---------- Scheduler-friendly: check if period elapsed ---------- */
uint8_t SysTick_CheckPeriod(uint32_t* last_time, uint32_t period_ms)
{
    uint32_t now = SysTick_GetTime();

    if ((now - *last_time) >= period_ms)
    {
        *last_time = now;  // update last run time (create task name separately)
        return 1;          // period completed → task can run
    }
    return 0;              // not yet
}
