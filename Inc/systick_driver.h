#ifndef SYSTICK_DRIVER_H
#define SYSTICK_DRIVER_H

#include <stdint.h>

/* SysTick register definitions */
#define SYSTICK_BASE_ADDR 0xE000E010

typedef union {
    struct {
        volatile uint32_t ENABLE    : 1;  // start/stop counter
        volatile uint32_t TICKINT   : 1;  // enable interrupt
        volatile uint32_t CLKSOURCE : 1;  // select clock
        volatile uint32_t RESERVED  : 13;
        volatile uint32_t COUNTFLAG : 1;  // 1 when counter reaches 0
        volatile uint32_t RESERVED2 : 15;
    } bit;
    volatile uint32_t reg;
} SYST_CSR_t;

typedef struct {
    SYST_CSR_t CSR;
    volatile uint32_t RVR;
    volatile uint32_t CVR;
    volatile uint32_t CALIB;
} SYSTICK_RegDef_t;

#define SYSTICK ((SYSTICK_RegDef_t*) SYSTICK_BASE_ADDR)

/* ---------- API ---------- */
void SysTick_Init_1ms(void);                       // initialize SysTick
void SysTick_Handler(void);                        // ISR
uint32_t SysTick_GetTime(void);                    // get current ms
void SysTick_DelayMs(uint32_t ms);                // blocking delay
uint8_t SysTick_CheckPeriod(uint32_t* last_time, uint32_t period_ms); // non-blocking scheduler

#endif
