#ifndef SCB_DRIVER_H
#define SCB_DRIVER_H

#include <stdint.h>

/* SCB base address */
#define SCB_BASE_ADDR   0xE000ED00

/* AIRCR write key (mandatory) */
#define SCB_AIRCR_VECTKEY   0x5FA

/* Priority grouping options */
typedef enum
{
    SCB_PRIGROUP_0,   /* 0 preempt, 4 sub */
    SCB_PRIGROUP_1,   /* 1 preempt, 3 sub */
    SCB_PRIGROUP_2,   /* 2 preempt, 2 sub */
    SCB_PRIGROUP_3,   /* 3 preempt, 1 sub */
    SCB_PRIGROUP_4    /* 4 preempt, 0 sub */
} SCB_PriorityGroup_t;

/* SCB register map */
typedef struct
{
    volatile uint32_t CPUID;
    volatile uint32_t ICSR;
    volatile uint32_t VTOR;
    volatile uint32_t AIRCR;
    volatile uint32_t SCR;
    volatile uint32_t CCR;
    volatile uint32_t SHPR1;
    volatile uint32_t SHPR2;
    volatile uint32_t SHPR3;
    volatile uint32_t SHCSR;
    volatile uint32_t CFSR;
    volatile uint32_t HFSR;
    uint32_t RESERVED;
    volatile uint32_t MMFAR;
    volatile uint32_t BFAR;
    volatile uint32_t AFSR;
} SCB_RegDef_t;

/* SCB instance */
#define SCB   ((SCB_RegDef_t *)SCB_BASE_ADDR)

/* APIs */
void SCB_SetPriorityGrouping(SCB_PriorityGroup_t group);
SCB_PriorityGroup_t SCB_GetPriorityGrouping(void);

void SCB_SetUnprivileged(void);
void SCB_SetPrivileged(void);

void SCB_SelectPSP(void);
void SCB_SelectMSP(void);

/* System reset API */
void SCB_SystemReset(void);

#endif
