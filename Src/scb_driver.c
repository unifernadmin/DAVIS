#include "scb_driver.h"

/* =========================================================
 * Set Priority Grouping
 * ========================================================= */
void SCB_SetPriorityGrouping(SCB_PriorityGroup_t group)
{
	uint32_t temp;

	    temp = SCB->AIRCR;                  /* Read current AIRCR value */

	    temp &= ~(0xFFFF << 16);            /* Clear old VECTKEY */
	    temp &= ~(0x7 << 8);                /* Clear PRIGROUP bits */

	    temp |= (SCB_AIRCR_VECTKEY << 16);  /* Write required key */
	    temp |= ((uint32_t)group << 8);     /* Set priority grouping */

	    SCB->AIRCR = temp;                  /* Write back to AIRCR */
}

/* =========================================================
 * Get Priority Grouping
 * ========================================================= */
SCB_PriorityGroup_t SCB_GetPriorityGrouping(void)
{
    return (SCB_PriorityGroup_t)((SCB->AIRCR >> 8) & 0x7);
}

/* =========================================================
 * Switch to Unprivileged Mode
 * CONTROL[0] = 1
 * ========================================================= */
void SCB_SetUnprivileged(void)
{
    __asm volatile ("MRS r0, CONTROL");   /* Read CONTROL register */
    __asm volatile ("ORR r0, r0, #1");    /* Set bit 0 (Unprivileged) */
    __asm volatile ("MSR CONTROL, r0");   /* Write back to CONTROL */
    __asm volatile ("ISB");               /* Apply change immediately */
}

/* =========================================================
 * Switch to Privileged Mode
 * CONTROL[0] = 0
 * ========================================================= */
void SCB_SetPrivileged(void)
{
    __asm volatile ("MRS r0, CONTROL");   /* Read CONTROL register */
    __asm volatile ("BIC r0, r0, #1");    /* Clear bit 0 (Privileged) */
    __asm volatile ("MSR CONTROL, r0");   /* Write back to CONTROL */
    __asm volatile ("ISB");               /* Synchronize pipeline */
}

/* =========================================================
 * Select PSP in Thread Mode
 * CONTROL[1] = 1
 * ========================================================= */
void SCB_SelectPSP(void)
{
    __asm volatile ("MRS r0, CONTROL");   /* Read CONTROL */
    __asm volatile ("ORR r0, r0, #2");    /* Select PSP */
    __asm volatile ("MSR CONTROL, r0");   /* Update CONTROL */
    __asm volatile ("ISB");               /* Apply stack change */
}

/* =========================================================
 * Select MSP in Thread Mode
 * CONTROL[1] = 0
 * ========================================================= */
void SCB_SelectMSP(void)
{
    __asm volatile ("MRS r0, CONTROL");   /* Read CONTROL */
    __asm volatile ("BIC r0, r0, #2");    /* Select MSP */
    __asm volatile ("MSR CONTROL, r0");   /* Update CONTROL */
    __asm volatile ("ISB");               /* Apply stack change */
}

/* =========================================================
 * System Reset using AIRCR
 * SYSRESETREQ bit
 * ========================================================= */
void SCB_SystemReset(void)
{
    uint32_t temp;

    temp = SCB->AIRCR;                  /* Read current AIRCR */

    temp &= ~(0xFFFF << 16);            /* Clear old VECTKEY */
    temp |= (SCB_AIRCR_VECTKEY << 16);  /* Write required key */

    temp |= (1 << 2);                   /* Set SYSRESETREQ bit */

    SCB->AIRCR = temp;                  /* Trigger system reset */

    while (1);                          /* Wait till reset happens */
}
