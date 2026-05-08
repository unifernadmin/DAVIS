#include "keypad_driver.h"
#include "systick_driver.h"   // for SysTick_DelayMs()

/* ---------- Internal: Enable Pull-up ---------- */
static void Keypad_EnablePullup(uint8_t pin)
{
    // Clear 2 bits
    KEYPAD_PORT->PUPDR &= ~(3U << (pin * 2));

    // Set pull-up (01)
    KEYPAD_PORT->PUPDR |=  (1U << (pin * 2));
}

/* ---------- Internal Scan ---------- */
static char Keypad_Scan(void)
{
    char key = 0;

    // Set all rows HIGH (idle state)
    GPIO_Write(KEYPAD_PORT, KEYPAD_R1, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R2, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R3, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R4, 1);

    // -------- ROW 1 --------
    GPIO_Write(KEYPAD_PORT, KEYPAD_R1, 0);
    SysTick_DelayMs(1);                         // settle

    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C1)) key = '1';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C2)) key = '2';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C3)) key = '3';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C4)) key = 'A';

    GPIO_Write(KEYPAD_PORT, KEYPAD_R1, 1);

    // -------- ROW 2 --------
    GPIO_Write(KEYPAD_PORT, KEYPAD_R2, 0);
    SysTick_DelayMs(1);                         // settle

    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C1)) key = '4';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C2)) key = '5';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C3)) key = '6';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C4)) key = 'B';

    GPIO_Write(KEYPAD_PORT, KEYPAD_R2, 1);

    // -------- ROW 3 --------
    GPIO_Write(KEYPAD_PORT, KEYPAD_R3, 0);
    SysTick_DelayMs(1);                         // settle

    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C1)) key = '7';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C2)) key = '8';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C3)) key = '9';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C4)) key = 'C';

    GPIO_Write(KEYPAD_PORT, KEYPAD_R3, 1);

    // -------- ROW 4 --------
    GPIO_Write(KEYPAD_PORT, KEYPAD_R4, 0);
    SysTick_DelayMs(1);                         // settle

    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C1)) key = '*';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C2)) key = '0';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C3)) key = '#';
    if(!GPIO_Read(KEYPAD_PORT, KEYPAD_C4)) key = 'D';

    GPIO_Write(KEYPAD_PORT, KEYPAD_R4, 1);

    return key;
}

/* ---------- Init ---------- */
void Keypad_Init(void)
{
    // Rows → Output
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_R1, GPIO_OUTPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_R2, GPIO_OUTPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_R3, GPIO_OUTPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_R4, GPIO_OUTPUT);

    // Columns → Input
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_C1, GPIO_INPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_C2, GPIO_INPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_C3, GPIO_INPUT);
    GPIO_SetMode(KEYPAD_PORT, KEYPAD_C4, GPIO_INPUT);

    // Enable pull-up on columns (direct bare-metal)
    Keypad_EnablePullup(KEYPAD_C1);
    Keypad_EnablePullup(KEYPAD_C2);
    Keypad_EnablePullup(KEYPAD_C3);
    Keypad_EnablePullup(KEYPAD_C4);

    // Set all rows HIGH (idle)
    GPIO_Write(KEYPAD_PORT, KEYPAD_R1, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R2, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R3, 1);
    GPIO_Write(KEYPAD_PORT, KEYPAD_R4, 1);
}

/* ---------- Non-blocking Get Key ---------- */
char Keypad_GetKey(void)
{
    static char last_key = 0;
    char key = Keypad_Scan();

    if(key != 0 && last_key == 0)
    {
        last_key = key;
        return key;
    }

    if(key == 0)
    {
        last_key = 0;
    }

    return 0;
}
