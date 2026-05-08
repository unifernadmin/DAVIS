#include "nvic_driver.h"
#include "scb_driver.h"

void __irq_activate(void){
	__asm volatile ("CPSIE i");
}

void __irq_deactivate(void){
	__asm volatile ("CPSID i");
}

void NVIC_EnableIRQ(IRQ_Source irq)
{
    NVIC->ISER[irq / 32] = (1 << (irq % 32));
}

void NVIC_DisableIRQ(IRQ_Source irq)
{
    NVIC->ICER[irq / 32] = (1 << (irq % 32));
}

void NVIC_SetPendingIRQ(IRQ_Source irq)
{
    NVIC->ISPR[irq / 32] = (1 << (irq % 32));
}

void NVIC_ClearPendingIRQ(IRQ_Source irq)
{
    NVIC->ICPR[irq / 32] = (1 << (irq % 32));
}

void NVIC_SetPriority(IRQ_Source irq, uint8_t preempt_prio, uint8_t sub_prio)
{
	/* =========================
	       DEFAULT PRIORITY GROUPING
	       2 bits preemptive, 2 bits sub priority
	       If you want to change this default,
	       modify the SCB_SetPriorityGrouping() value below.
	       ========================= */
    SCB_SetPriorityGrouping(SCB_PRIGROUP_2);
    uint8_t prigroup = SCB_GetPriorityGrouping();
    uint8_t sub_bits = 4 - prigroup;
    uint8_t priority = (preempt_prio << sub_bits) | sub_prio;
    NVIC->IPR[irq] = (priority << 4);
}
