#ifndef TIMER_DRIVER_H
#define TIMER_DRIVER_H

#include <stdint.h>

/* ---------- TIM2 Base Address ---------- */
#define TIM2_BASE 0x40000000

/* ---------- Timer Register Map ---------- */
typedef struct
{
    volatile uint32_t CR1;       // 0x00
    volatile uint32_t CR2;       // 0x04
    volatile uint32_t SMCR;      // 0x08
    volatile uint32_t DIER;      // 0x0C
    volatile uint32_t SR;        // 0x10
    volatile uint32_t EGR;       // 0x14
    volatile uint32_t CCMR1;     // 0x18
    volatile uint32_t CCMR2;     // 0x1C
    volatile uint32_t CCER;      // 0x20
    volatile uint32_t CNT;       // 0x24
    volatile uint32_t PSC;       // 0x28
    volatile uint32_t ARR;       // 0x2C
    volatile uint32_t RESERVED1; // 0x30
    volatile uint32_t CCR1;      // 0x34
    volatile uint32_t CCR2;      // 0x38
    volatile uint32_t CCR3;      // 0x3C
    volatile uint32_t CCR4;      // 0x40
    volatile uint32_t RESERVED2; // 0x44
    volatile uint32_t DCR;       // 0x48
    volatile uint32_t DMAR;      // 0x4C
    volatile uint32_t OR;        // 0x50
} TIM_RegDef_t;

/* ---------- Timer Pointer ---------- */
#define TIM2 ((TIM_RegDef_t*)TIM2_BASE)

/* ---------- Timer API ---------- */
void Timer_Init(TIM_RegDef_t *TIMx, uint32_t tick_hz, uint32_t timer_clk_hz);
void Timer_Start(TIM_RegDef_t *TIMx);
void Timer_Stop(TIM_RegDef_t *TIMx);
void Timer_Reset(TIM_RegDef_t *TIMx);
uint32_t Timer_GetCount(TIM_RegDef_t *TIMx);
void Timer_DelayUs(TIM_RegDef_t *TIMx, uint32_t us);

#endif
