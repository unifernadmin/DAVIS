#include "sensors_driver.h"

void Sensors_Init(void)
{
    GPIO_SetMode(GPIOB, 0, GPIO_ANALOG);   // PB0 → LDR   → CH8
    GPIO_SetMode(GPIOB, 1, GPIO_ANALOG);   // PB1 → Smoke → CH9
    GPIO_SetMode(GPIOC, 5, GPIO_ANALOG);   // PC5 → Fuel  → CH15
    GPIO_SetMode(GPIOC, 1, GPIO_ANALOG);   // PC1 → Piezo → CH11
    GPIO_SetMode(GPIOC, 2, GPIO_ANALOG);   // PC2 → VRx   → CH12
    GPIO_SetMode(GPIOC, 3, GPIO_ANALOG);   // PC3 → VRy   → CH13
    GPIO_SetMode(GPIOB, 5, GPIO_INPUT);    // PB5 → Joystick SW
    GPIO_SetMode(GPIOE, 5, GPIO_OUTPUT);   // PE5 → Buzzer

    ADC_SetSampleTime(ADC1, ADC_CH8,  ADC_SAMPLE_480);
    ADC_SetSampleTime(ADC1, ADC_CH9,  ADC_SAMPLE_480);
    ADC_SetSampleTime(ADC1, ADC_CH15, ADC_SAMPLE_480);
    ADC_SetSampleTime(ADC1, ADC_CH11, ADC_SAMPLE_480);
    ADC_SetSampleTime(ADC1, ADC_CH12, ADC_SAMPLE_480);
    ADC_SetSampleTime(ADC1, ADC_CH13, ADC_SAMPLE_480);
}

float Sensors_GetLDR(void)
{
    return (ADC_Read(ADC1, ADC_CH8) / 4095.0f) * 100.0f;
}

float Sensors_GetSmoke(void)
{
    return (ADC_Read(ADC1, ADC_CH9) / 4095.0f) * 100.0f;
}

float Sensors_GetFuel(void)
{
    return (ADC_Read(ADC1, ADC_CH15) / 4095.0f) * 100.0f;
}

uint16_t Sensors_GetPiezo(void)
{
    return (uint16_t)ADC_Read(ADC1, ADC_CH11);
}

uint8_t Sensors_GetJoystickSW(void)
{
    return (GPIO_Read(GPIOB, 5) == 0);
}

void Buzzer_On(void)
{
    GPIO_Write(GPIOE, 5, 1);
}

void Buzzer_Off(void)
{
    GPIO_Write(GPIOE, 5, 0);
}

void Buzzer_Beep(uint32_t duration_ms)
{
    Buzzer_On();
    SysTick_DelayMs(duration_ms);
    Buzzer_Off();
}

Gear_t Sensors_GetGear(void)
{
    uint16_t vrx = (uint16_t)ADC_Read(ADC1, ADC_CH12);
    uint16_t vry = (uint16_t)ADC_Read(ADC1, ADC_CH13);

    uint8_t x_left   = (vrx < JOY_LOW);
    uint8_t x_center = (vrx >= JOY_LOW && vrx <= JOY_HIGH);
    uint8_t x_right  = (vrx > JOY_HIGH);

    uint8_t y_top    = (vry < JOY_LOW);
    uint8_t y_bottom = (vry > JOY_HIGH);

    if (x_left   && y_top)    return GEAR_1;
    if (x_left   && y_bottom) return GEAR_2;
    if (x_center && y_top)    return GEAR_3;
    if (x_center && y_bottom) return GEAR_4;
    if (x_right  && y_top)    return GEAR_5;
    if (x_right  && y_bottom) return GEAR_R;

    return GEAR_NEUTRAL;
}

uint16_t Sensors_GetVRX(void)
{
    return (uint16_t)ADC_Read(ADC1, ADC_CH12);
}

uint16_t Sensors_GetVRY(void)
{
    return (uint16_t)ADC_Read(ADC1, ADC_CH13);
}

const char* Gear_ToString(Gear_t gear)
{
    switch (gear) {
        case GEAR_1: return "1st ";
        case GEAR_2: return "2nd ";
        case GEAR_3: return "3rd ";
        case GEAR_4: return "4th ";
        case GEAR_5: return "5th ";
        case GEAR_R: return "REV ";
        default:     return "NEU ";
    }
}
