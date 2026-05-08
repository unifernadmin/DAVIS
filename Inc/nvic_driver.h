#ifndef NVIC_DRIVER_H
#define NVIC_DRIVER_H

#include <stdint.h>

/* ================= IRQ NUMBERS =================
   Order must match STM32F407 vector table */
typedef enum {
IRQ_WWDG, IRQ_PVD, IRQ_TAMP_STAMP, IRQ_RTC_WKUP, IRQ_FLASH, IRQ_RCC,
IRQ_EXTI0, IRQ_EXTI1, IRQ_EXTI2, IRQ_EXTI3, IRQ_EXTI4,
IRQ_DMA1_Stream0, IRQ_DMA1_Stream1, IRQ_DMA1_Stream2, IRQ_DMA1_Stream3,
IRQ_DMA1_Stream4, IRQ_DMA1_Stream5, IRQ_DMA1_Stream6, IRQ_ADC,
IRQ_CAN1_TX, IRQ_CAN1_RX0, IRQ_CAN1_RX1, IRQ_CAN1_SCE, IRQ_EXTI9_5,
IRQ_TIM1_BRK_TIM9, IRQ_TIM1_UP_TIM10, IRQ_TIM1_TRG_COM_TIM11, IRQ_TIM1_CC,
IRQ_TIM2, IRQ_TIM3, IRQ_TIM4,
IRQ_I2C1_EV, IRQ_I2C1_ER, IRQ_I2C2_EV, IRQ_I2C2_ER,
IRQ_SPI1, IRQ_SPI2,
IRQ_USART1, IRQ_USART2, IRQ_USART3, IRQ_EXTI15_10,
IRQ_RTC_Alarm, IRQ_OTG_FS_WKUP,
IRQ_TIM8_BRK_TIM12, IRQ_TIM8_UP_TIM13, IRQ_TIM8_TRG_COM_TIM14, IRQ_TIM8_CC,
IRQ_DMA1_Stream7, IRQ_FSMC, IRQ_SDIO, IRQ_TIM5, IRQ_SPI3,
IRQ_UART4, IRQ_UART5, IRQ_TIM6_DAC, IRQ_TIM7,
IRQ_DMA2_Stream0, IRQ_DMA2_Stream1, IRQ_DMA2_Stream2,
IRQ_DMA2_Stream3, IRQ_DMA2_Stream4,
IRQ_ETH, IRQ_ETH_WKUP,
IRQ_CAN2_TX, IRQ_CAN2_RX0, IRQ_CAN2_RX1, IRQ_CAN2_SCE,
IRQ_OTG_FS,
IRQ_DMA2_Stream5, IRQ_DMA2_Stream6, IRQ_DMA2_Stream7,
IRQ_USART6,
IRQ_I2C3_EV, IRQ_I2C3_ER,
IRQ_OTG_HS_EP1_OUT, IRQ_OTG_HS_EP1_IN, IRQ_OTG_HS_WKUP, IRQ_OTG_HS,
IRQ_DCMI, IRQ_CRYP, IRQ_HASH_RNG, IRQ_FPU
} IRQ_Source;


#define NVIC_BASE_ADDR   0xE000E100

typedef struct
{
    volatile uint32_t ISER[8];
    uint32_t RESERVED0[24];
    volatile uint32_t ICER[8];
    uint32_t RESERVED1[24];
    volatile uint32_t ISPR[8];
    uint32_t RESERVED2[24];
    volatile uint32_t ICPR[8];
    uint32_t RESERVED3[24];
    volatile uint32_t IABR[8];
    uint32_t RESERVED4[56];
    volatile uint8_t  IPR[240];
} NVIC_TypeDef;

#define NVIC ((NVIC_TypeDef*)NVIC_BASE_ADDR)

/* ================= API ================= */

void __irq_activate(void);
void __irq_deactivate(void);
void NVIC_EnableIRQ(IRQ_Source irq);
void NVIC_DisableIRQ(IRQ_Source irq);
void NVIC_SetPendingIRQ(IRQ_Source irq);
void NVIC_ClearPendingIRQ(IRQ_Source irq);
void NVIC_SetPriority(IRQ_Source irq, uint8_t preempt_prio, uint8_t sub_prio);


#endif
