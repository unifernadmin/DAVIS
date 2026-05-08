#include "ir_driver.h"

/* ---------------------------------------------------
   Read IR input pin
--------------------------------------------------- */
static uint8_t IR_ReadPin(void)
{
    return GPIO_Read(IR_PORT, IR_PIN);
}

/* ---------------------------------------------------
   Wait until pin becomes desired state
   timeout_us = max wait time in microseconds
--------------------------------------------------- */
static uint8_t IR_WaitForState(uint8_t state, uint32_t timeout_us)
{
    Timer_Reset(TIM2);

    while (Timer_GetCount(TIM2) < timeout_us)
    {
        if (IR_ReadPin() == state)
            return 1;
    }

    return 0;
}

/* ---------------------------------------------------
   Measure how long pin stays in given state
   returns pulse width in microseconds
--------------------------------------------------- */
static uint32_t IR_MeasurePulse(uint8_t state, uint32_t timeout_us)
{
    Timer_Reset(TIM2);

    while (IR_ReadPin() == state)
    {
        if (Timer_GetCount(TIM2) >= timeout_us)
            break;
    }

    return Timer_GetCount(TIM2);
}

/* ---------------------------------------------------
   Initialize IR pin
--------------------------------------------------- */
void IR_Init(void)
{
    GPIO_SetMode(IR_PORT, IR_PIN, GPIO_INPUT);
}

/* ---------------------------------------------------
   NEC IR Decode
   Returns:
      1 = success
      0 = fail
--------------------------------------------------- */
uint8_t IR_ReadNEC(uint32_t *data)
{
    uint32_t i;
    uint32_t lowTime, highTime;
    uint32_t result = 0;

    if (data == 0)
        return 0;

    /* Wait for start LOW */
    if (!IR_WaitForState(0, 50000))
        return 0;

    /* Measure start LOW (~9ms) */
    lowTime = IR_MeasurePulse(0, 15000);

    /* Measure start HIGH (~4.5ms) */
    highTime = IR_MeasurePulse(1, 8000);

    /* NEC start validation */
    if (lowTime < 8000 || lowTime > 10000)
        return 0;

    if (highTime < 3500 || highTime > 5000)
        return 0;

    /* Read 32 bits */
    for (i = 0; i < 32; i++)
    {
        /* LOW part of bit (~560us) */
        lowTime = IR_MeasurePulse(0, 1200);

        if (lowTime < 300 || lowTime > 800)
            return 0;

        /* HIGH part decides 0 or 1 */
        highTime = IR_MeasurePulse(1, 2500);

        if (highTime > 1000)
        {
            result |= (1UL << i);   // bit = 1
        }
        /* else bit = 0 */
    }

    *data = result;
    return 1;
}
