#ifndef ADC_DRIVER_H
#define ADC_DRIVER_H

#include <stdint.h>

/* ---------- ADC Base Addresses ---------- */
#define ADC1_BASE 0x40012000
#define ADC2_BASE 0x40012100
#define ADC3_BASE 0x40012200

/* ---------- ADC Register Map ---------- */
typedef struct
{
    volatile uint32_t SR;        // 0x00
    volatile uint32_t CR1;       // 0x04
    volatile uint32_t CR2;       // 0x08
    volatile uint32_t SMPR1;     // 0x0C
    volatile uint32_t SMPR2;     // 0x10
    volatile uint32_t JOFR1;     // 0x14
    volatile uint32_t JOFR2;     // 0x18
    volatile uint32_t JOFR3;     // 0x1C
    volatile uint32_t JOFR4;     // 0x20
    volatile uint32_t HTR;       // 0x24
    volatile uint32_t LTR;       // 0x28
    volatile uint32_t SQR1;      // 0x2C
    volatile uint32_t SQR2;      // 0x30
    volatile uint32_t SQR3;      // 0x34
    volatile uint32_t JSQR;      // 0x38
    volatile uint32_t JDR1;      // 0x3C
    volatile uint32_t JDR2;      // 0x40
    volatile uint32_t JDR3;      // 0x44
    volatile uint32_t JDR4;      // 0x48
    volatile uint32_t DR;        // 0x4C
} ADC_RegDef_t;

/* ---------- ADC Pointers ---------- */
#define ADC1 ((ADC_RegDef_t*)ADC1_BASE)
#define ADC2 ((ADC_RegDef_t*)ADC2_BASE)
#define ADC3 ((ADC_RegDef_t*)ADC3_BASE)

/* ---------- ADC Channels ---------- */
typedef enum
{
    ADC_CH0 = 0,
    ADC_CH1,
    ADC_CH2,
    ADC_CH3,
    ADC_CH4,
    ADC_CH5,
    ADC_CH6,
    ADC_CH7,
    ADC_CH8,
    ADC_CH9,
    ADC_CH10,
    ADC_CH11,
    ADC_CH12,
    ADC_CH13,
    ADC_CH14,
    ADC_CH15
} ADC_Channel_t;

/* ---------- ADC Sample Time ---------- */
typedef enum
{
    ADC_SAMPLE_3 = 0,
    ADC_SAMPLE_15,
    ADC_SAMPLE_28,
    ADC_SAMPLE_56,
    ADC_SAMPLE_84,
    ADC_SAMPLE_112,
    ADC_SAMPLE_144,
    ADC_SAMPLE_480
} ADC_SampleTime_t;

/* ---------- ADC API ---------- */
void ADC_Init(ADC_RegDef_t *ADCx);
void ADC_SetSampleTime(ADC_RegDef_t *ADCx, ADC_Channel_t channel, ADC_SampleTime_t sampleTime);
uint16_t ADC_Read(ADC_RegDef_t *ADCx, ADC_Channel_t channel);

#endif
