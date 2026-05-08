#include "adc_driver.h"

void ADC_Init(ADC_RegDef_t *ADCx)
{
    /* ---------- 12-bit resolution ---------- */
    ADCx->CR1 &= ~(0x3 << 24);

    /* ---------- Right alignment ---------- */
    ADCx->CR2 &= ~(1 << 11);

    /* ---------- Single conversion sequence length = 1 ---------- */
    ADCx->SQR1 &= ~(0xF << 20);

    /* ---------- Turn ON ADC ---------- */
    ADCx->CR2 |= (1 << 0);
}

void ADC_SetSampleTime(ADC_RegDef_t *ADCx, ADC_Channel_t channel, ADC_SampleTime_t sampleTime)
{
    if(channel <= ADC_CH9)
    {
        ADCx->SMPR2 &= ~(0x7 << (3 * channel));
        ADCx->SMPR2 |=  (sampleTime << (3 * channel));
    }
    else
    {
        uint8_t ch = channel - 10;
        ADCx->SMPR1 &= ~(0x7 << (3 * ch));
        ADCx->SMPR1 |=  (sampleTime << (3 * ch));
    }
}

uint16_t ADC_Read(ADC_RegDef_t *ADCx, ADC_Channel_t channel)
{
    /* ---------- Select channel ---------- */
    ADCx->SQR3 = 0;
    ADCx->SQR3 |= channel;

    /* ---------- Start conversion ---------- */
    ADCx->CR2 |= (1 << 30);

    /* ---------- Wait for conversion complete ---------- */
    while(!(ADCx->SR & (1 << 1)));

    /* ---------- Return ADC value ---------- */
    return (uint16_t)(ADCx->DR);
}
