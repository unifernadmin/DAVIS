#include "timer_driver.h"

/* ---------------------------------------------------
   Generic timer init

   Example:
   Timer_Init(TIM2, 1000000, 16000000);

   tick_hz      = desired timer tick
   timer_clk_hz = actual timer input clock
--------------------------------------------------- */
void Timer_Init(TIM_RegDef_t *TIMx, uint32_t tick_hz, uint32_t timer_clk_hz)
{
    uint32_t psc;

    psc = (timer_clk_hz / tick_hz) - 1;

    TIMx->CR1 = 0x0000;          // stop timer, upcounting
    TIMx->PSC = psc;             // prescaler
    TIMx->ARR = 0xFFFFFFFF;      // max auto reload
    TIMx->CNT = 0;
    TIMx->EGR |= (1 << 0);       // force update
    TIMx->CR1 |= (1 << 0);       // enable counter
}

void Timer_Start(TIM_RegDef_t *TIMx)
{
    TIMx->CR1 |= (1 << 0);
}

void Timer_Stop(TIM_RegDef_t *TIMx)
{
    TIMx->CR1 &= ~(1 << 0);
}

void Timer_Reset(TIM_RegDef_t *TIMx)
{
    TIMx->CNT = 0;
}

uint32_t Timer_GetCount(TIM_RegDef_t *TIMx)
{
    return TIMx->CNT;
}

void Timer_DelayUs(TIM_RegDef_t *TIMx, uint32_t us)
{
    Timer_Reset(TIMx);

    while(Timer_GetCount(TIMx) < us);
}
