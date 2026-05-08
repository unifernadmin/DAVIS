#include "lcd_driver.h"

/* =========================================================
   INTERNAL STATE
   ========================================================= */
static uint8_t lcd_current_page = 0;
static uint8_t lcd_virtual_row  = 0;
static uint8_t lcd_virtual_col  = 0;

static volatile uint8_t lcd_page_switch_request = 0;

static char lcd_buffer[LCD_TOTAL_ROWS][LCD_COLS + 1];

static void (*LCD_PageSwitchCallback)(void) = 0;

/* =========================================================
   LOW LEVEL
   ========================================================= */
static void LCD_EnablePulse(void)
{
    GPIO_Write(LCD_GPIO_PORT, LCD_EN_PIN, 1);
    SysTick_DelayMs(1);
    GPIO_Write(LCD_GPIO_PORT, LCD_EN_PIN, 0);
    SysTick_DelayMs(1);
}

static void LCD_Send4Bits(uint8_t data)
{
    GPIO_Write(LCD_GPIO_PORT, LCD_D4_PIN, (data >> 0) & 0x01);
    GPIO_Write(LCD_GPIO_PORT, LCD_D5_PIN, (data >> 1) & 0x01);
    GPIO_Write(LCD_GPIO_PORT, LCD_D6_PIN, (data >> 2) & 0x01);
    GPIO_Write(LCD_GPIO_PORT, LCD_D7_PIN, (data >> 3) & 0x01);
    LCD_EnablePulse();
}

static void LCD_SendCommand(uint8_t cmd)
{
    GPIO_Write(LCD_GPIO_PORT, LCD_RS_PIN, 0);
    LCD_Send4Bits(cmd >> 4);
    LCD_Send4Bits(cmd & 0x0F);
    SysTick_DelayMs(2);
}

static void LCD_SendData(uint8_t data)
{
    GPIO_Write(LCD_GPIO_PORT, LCD_RS_PIN, 1);
    LCD_Send4Bits(data >> 4);
    LCD_Send4Bits(data & 0x0F);
    SysTick_DelayMs(2);
}

/* =========================================================
   INTERNAL HELPERS
   ========================================================= */
static void LCD_SetPhysicalCursor(uint8_t row, uint8_t col)
{
    uint8_t address;
    if(row == 0) address = 0x80 + col;
    else         address = 0xC0 + col;
    LCD_SendCommand(address);
}

static void LCD_BufferInit(void)
{
    uint8_t i, j;
    for(i = 0; i < LCD_TOTAL_ROWS; i++)
    {
        for(j = 0; j < LCD_COLS; j++)
            lcd_buffer[i][j] = ' ';
        lcd_buffer[i][LCD_COLS] = '\0';
    }
}

/* =========================================================
   RANDOM DIGITAL REVEAL ANIMATION
   ========================================================= */
static void LCD_RevealPageRandom(uint8_t row0, uint8_t row1)
{
    uint8_t order[16] = {7, 2, 13, 0, 10, 5, 15, 1, 8, 12, 3, 14, 6, 11, 4, 9};
    uint8_t i, pos;

    for(i = 0; i < 16; i++)
    {
        pos = order[i];

        LCD_SetPhysicalCursor(0, pos);
        LCD_SendData(lcd_buffer[row0][pos]);

        LCD_SetPhysicalCursor(1, pos);
        LCD_SendData(lcd_buffer[row1][pos]);

        SysTick_DelayMs(30);
    }
}

/* =========================================================
   LCD INIT / CLEAR
   ========================================================= */
void LCD_Init(void)
{
    GPIO_SetMode(LCD_GPIO_PORT, LCD_RS_PIN, GPIO_OUTPUT);
    GPIO_SetMode(LCD_GPIO_PORT, LCD_EN_PIN, GPIO_OUTPUT);
    GPIO_SetMode(LCD_GPIO_PORT, LCD_D4_PIN, GPIO_OUTPUT);
    GPIO_SetMode(LCD_GPIO_PORT, LCD_D5_PIN, GPIO_OUTPUT);
    GPIO_SetMode(LCD_GPIO_PORT, LCD_D6_PIN, GPIO_OUTPUT);
    GPIO_SetMode(LCD_GPIO_PORT, LCD_D7_PIN, GPIO_OUTPUT);

    SysTick_DelayMs(40);

    LCD_Send4Bits(0x03); SysTick_DelayMs(5);
    LCD_Send4Bits(0x03); SysTick_DelayMs(1);
    LCD_Send4Bits(0x03); SysTick_DelayMs(1);
    LCD_Send4Bits(0x02);

    LCD_SendCommand(0x28);
    LCD_SendCommand(0x0C);
    LCD_SendCommand(0x06);

    LCD_Clear();
    LCD_BufferInit();

    lcd_current_page = 0;
    lcd_virtual_row  = 0;
    lcd_virtual_col  = 0;
}

void LCD_Clear(void)
{
    LCD_SendCommand(0x01);
    SysTick_DelayMs(5);
}

void LCD_ClearAllPages(void)
{
    LCD_BufferInit();
    LCD_RefreshPage();
}

/* =========================================================
   VIRTUAL CURSOR + BUFFER WRITE
   ========================================================= */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    if(row >= LCD_TOTAL_ROWS) return;
    if(col >= LCD_COLS)       return;
    lcd_virtual_row = row;
    lcd_virtual_col = col;
}

void LCD_SendChar(char ch)
{
    uint8_t page_of_row, physical_row;

    if(lcd_virtual_row >= LCD_TOTAL_ROWS || lcd_virtual_col >= LCD_COLS)
        return;

    lcd_buffer[lcd_virtual_row][lcd_virtual_col] = ch;

    page_of_row  = lcd_virtual_row / 2;
    physical_row = lcd_virtual_row % 2;

    if(page_of_row == lcd_current_page)
    {
        LCD_SetPhysicalCursor(physical_row, lcd_virtual_col);
        LCD_SendData((uint8_t)ch);
    }

    lcd_virtual_col++;
}

void LCD_SendString(const char *str)
{
    while(*str && lcd_virtual_col < LCD_COLS)
        LCD_SendChar(*str++);
}

/* =========================================================
   PAGE CONTROL
   ========================================================= */
void LCD_RefreshPage(void)
{
    uint8_t row0 = lcd_current_page * 2;
    uint8_t row1 = row0 + 1;
    uint8_t i;

    LCD_Clear();

    LCD_SetPhysicalCursor(0, 0);
    for(i = 0; i < LCD_COLS; i++)
        LCD_SendData(lcd_buffer[row0][i]);

    LCD_SetPhysicalCursor(1, 0);
    for(i = 0; i < LCD_COLS; i++)
        LCD_SendData(lcd_buffer[row1][i]);
}

void LCD_SetPage(uint8_t page)
{
    if(page >= LCD_TOTAL_PAGES) return;
    lcd_current_page = page;
    LCD_RefreshPage();
}

uint8_t LCD_GetPage(void)
{
    return lcd_current_page;
}

void LCD_NextPage(void)
{
    uint8_t i;
    uint8_t next_page;
    uint8_t row0, row1;

    next_page = lcd_current_page + 1;
    if(next_page >= LCD_TOTAL_PAGES)
        next_page = 0;

    /* COVER ANIMATION — wipe from both sides */
    for(i = 0; i < 16; i++)
    {
        LCD_SetPhysicalCursor(0, i);
        LCD_SendData(0xFF);

        LCD_SetPhysicalCursor(1, 15 - i);
        LCD_SendData(0xFF);

        SysTick_DelayMs(28);
    }

    SysTick_DelayMs(100);

    lcd_current_page = next_page;
    row0 = lcd_current_page * 2;
    row1 = row0 + 1;

    /* RANDOM DIGITAL REVEAL */
    LCD_RevealPageRandom(row0, row1);
}

/* =========================================================
   PRINT HELPERS
   ========================================================= */
void LCD_PrintNumber(int32_t num)
{
    char buf[12];
    int i = 0;
    if(num == 0) { LCD_SendChar('0'); return; }
    if(num < 0)  { LCD_SendChar('-'); num = -num; }
    while(num > 0) { buf[i++] = (num % 10) + '0'; num /= 10; }
    while(i--) LCD_SendChar(buf[i]);
}

void LCD_PrintFloat(float val)
{
    char buf[12];
    int i = 0;
    int int_part = (int)val;
    int dec_part = (int)(((val - int_part) * 100) + 0.5f);

    if(val < 0)
    {
        LCD_SendChar('-');
        int_part = -int_part;
        dec_part = -dec_part;
    }

    if(int_part == 0)
        LCD_SendChar('0');
    else
    {
        while(int_part > 0) { buf[i++] = (int_part % 10) + '0'; int_part /= 10; }
        while(i--) LCD_SendChar(buf[i]);
    }

    LCD_SendChar('.');
    if(dec_part < 10) LCD_SendChar('0');
    LCD_SendChar((dec_part / 10) + '0');
    LCD_SendChar((dec_part % 10) + '0');
}

void LCD_PrintHex(uint8_t val)
{
    const char hex[] = "0123456789ABCDEF";
    LCD_SendChar(hex[(val >> 4) & 0x0F]);
    LCD_SendChar(hex[val & 0x0F]);
}

/* =========================================================
   EXTI INTEGRATION
   ========================================================= */
void LCD_EXTI_Init(uint8_t trigger_edge)
{
    GPIO_SetMode(GPIOE, 1, GPIO_INPUT);
    GPIOE->PUPDR &= ~(3U << (1 * 2));
    GPIOE->PUPDR |=  (1U << (1 * 2));

    SYSCFG->EXTICR[0] &= ~(0xFU << 4);
    SYSCFG->EXTICR[0] |=  (0x4U << 4);

    EXTI_Config(GPIOE, 1, trigger_edge);

}

void LCD_SetPageSwitchCallback(void (*callback)(void))
{
    LCD_PageSwitchCallback = callback;
}

/* Call in while(1) — executes page switch outside ISR */
void LCD_Process(void)
{
    if(lcd_page_switch_request)
    {
        lcd_page_switch_request = 0;

        /* Disable EXTI1 during animation to block all bounces */
        EXTI->IMR &= ~(1 << 1);

        LCD_NextPage();

        /* Clear any pending flags accumulated during animation */
        EXTI->PR = (1 << 1);

        /* Re-enable EXTI1 */
        EXTI->IMR |= (1 << 1);
    }
}

/* ISR */
void EXTI1_IRQHandler(void)
{
    EXTI_ClearPending(1);
    GPIO_Toggle(GPIOD, 12);
    lcd_page_switch_request = 1;
}
