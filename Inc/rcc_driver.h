#ifndef RCC_DRIVER_H
#define RCC_DRIVER_H

#include <stdint.h>


#define RCC_BASE_ADDR 0x40023800

typedef union
{
    struct {
        volatile uint32_t GPIOAEN     : 1;  // 0
        volatile uint32_t GPIOBEN     : 1;  // 1
        volatile uint32_t GPIOCEN     : 1;  // 2
        volatile uint32_t GPIODEN     : 1;  // 3
        volatile uint32_t GPIOEEN     : 1;  // 4
        volatile uint32_t GPIOFEN     : 1;  // 5
        volatile uint32_t GPIOGEN     : 1;  // 6
        volatile uint32_t GPIOHEN     : 1;  // 7
        volatile uint32_t GPIOIEN     : 1;  // 8
        volatile uint32_t RESERVED0   : 3;  // 9–11
        volatile uint32_t CRC         : 1;  // 12
        volatile uint32_t RESERVED1   : 5;  // 13–17
        volatile uint32_t BKPSRAM     : 1;  // 18
        volatile uint32_t RESERVED2   : 1;  // 19
        volatile uint32_t CCMRAM      : 1;  // 20
        volatile uint32_t DMA1        : 1;  // 21
        volatile uint32_t DMA2        : 1;  // 22
        volatile uint32_t RESERVED3   : 2;  // 23–24
        volatile uint32_t ETHMAC      : 1;  // 25
        volatile uint32_t ETHMACTX    : 1;  // 26
        volatile uint32_t ETHMACRX    : 1;  // 27
        volatile uint32_t ETHMACPTP   : 1;  // 28
        volatile uint32_t OTGHS       : 1;  // 29
        volatile uint32_t OTGHSULPI   : 1;  // 30
        volatile uint32_t RESERVED4   : 1;  // 31
    } bit;

    volatile uint32_t reg;
} RCC_AHB1ENR_t;

/* ================= APB1ENR ================= */
typedef union
{
    struct {
        volatile uint32_t TIM2   : 1;  // 0
        volatile uint32_t TIM3   : 1;  // 1
        volatile uint32_t TIM4   : 1;  // 2
        volatile uint32_t TIM5   : 1;  // 3
        volatile uint32_t TIM6   : 1;  // 4
        volatile uint32_t TIM7   : 1;  // 5
        volatile uint32_t TIM12  : 1;  // 6
        volatile uint32_t TIM13  : 1;  // 7
        volatile uint32_t TIM14  : 1;  // 8
        volatile uint32_t RESERVED0 : 2;
        volatile uint32_t WWDG   : 1;  // 11
        volatile uint32_t RESERVED1 : 2;
        volatile uint32_t SPI2   : 1;  // 14
        volatile uint32_t SPI3   : 1;  // 15
        volatile uint32_t RESERVED2 : 1;
        volatile uint32_t USART2 : 1;  // 17
        volatile uint32_t USART3 : 1;  // 18
        volatile uint32_t UART4  : 1;  // 19
        volatile uint32_t UART5  : 1;  // 20
        volatile uint32_t I2C1   : 1;  // 21
        volatile uint32_t I2C2   : 1;  // 22
        volatile uint32_t I2C3   : 1;  // 23
        volatile uint32_t RESERVED3 : 1;
        volatile uint32_t CAN1   : 1;  // 25
        volatile uint32_t CAN2   : 1;  // 26
        volatile uint32_t RESERVED4 : 1;
        volatile uint32_t PWR    : 1;  // 28
        volatile uint32_t DAC    : 1;  // 29
        volatile uint32_t RESERVED5 : 2;
    } bit;
    volatile uint32_t reg;
} RCC_APB1ENR_t;

/* ================= APB2ENR ================= */
typedef union
{
    struct {
        volatile uint32_t TIM1      : 1;  // 0
        volatile uint32_t TIM8      : 1;  // 1
        volatile uint32_t RESERVED0 : 2;  // 2-3
        volatile uint32_t USART1    : 1;  // 4
        volatile uint32_t USART6    : 1;  // 5
        volatile uint32_t RESERVED1 : 2;  // 6-7
        volatile uint32_t ADC1EN    : 1;  // 8
        volatile uint32_t ADC2EN    : 1;  // 9
        volatile uint32_t ADC3EN    : 1;  // 10
        volatile uint32_t SDIO      : 1;  // 11
        volatile uint32_t SPI1      : 1;  // 12
        volatile uint32_t SPI4      : 1;  // 13
        volatile uint32_t SYSCFG    : 1;  // 14  ← correct bit
        volatile uint32_t RESERVED2 : 1;  // 15
        volatile uint32_t TIM9      : 1;  // 16
        volatile uint32_t TIM10     : 1;  // 17
        volatile uint32_t TIM11     : 1;  // 18
        volatile uint32_t RESERVED3 : 13; // 19-31
    } bit;
    volatile uint32_t reg;
} RCC_APB2ENR_t;

/* ================= RCC Register Map ================= */
typedef struct
{
    volatile uint32_t CR;
    volatile uint32_t PLLCFGR;
    volatile uint32_t CFGR;
    volatile uint32_t CIR;
    volatile uint32_t AHB1RSTR;
    volatile uint32_t AHB2RSTR;
    volatile uint32_t AHB3RSTR;
    uint32_t RESERVED0;
    volatile uint32_t APB1RSTR;
    volatile uint32_t APB2RSTR;
    uint32_t RESERVED1[2];
    RCC_AHB1ENR_t AHB1ENR;   // 0x30
    volatile uint32_t AHB2ENR;
    volatile uint32_t AHB3ENR;
    uint32_t RESERVED2;
    RCC_APB1ENR_t APB1ENR;   // 0x40
    RCC_APB2ENR_t APB2ENR;   // 0x44
} RCC_RegDef_t;

/* RCC pointer */
#define RCC   ((RCC_RegDef_t*) RCC_BASE_ADDR)

/* ================= API Prototypes ================= */
void RCC_EnableGPIO(char port);
void RCC_EnableUSART(int usart);
void RCC_EnableTIM(int tim);
void RCC_EnableI2C1(void);
void RCC_EnableSPI1(void);
void RCC_EnableCAN1(void);
void RCC_EnableADC1(void);

#endif
