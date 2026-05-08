#ifndef LCD_DRIVER_H
#define LCD_DRIVER_H

#include <stdint.h>
#include "gpio_driver.h"
#include "systick_driver.h"
#include "exti_driver.h"

/* ================= LCD PIN CONFIG ================= */
#define LCD_GPIO_PORT   GPIOD
#define LCD_RS_PIN      1
#define LCD_EN_PIN      3
#define LCD_D4_PIN      0
#define LCD_D5_PIN      2
#define LCD_D6_PIN      4
#define LCD_D7_PIN      6

/* ================= LCD CONFIG ================= */
#define LCD_COLS            16
#define LCD_TOTAL_PAGES     3
#define LCD_TOTAL_ROWS      6


/* ================= LCD API ================= */
void LCD_Init(void);
void LCD_Clear(void);
void LCD_ClearAllPages(void);

void LCD_SendChar(char ch);
void LCD_SendString(const char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_PrintNumber(int32_t num);
void LCD_PrintFloat(float val);
void LCD_PrintHex(uint8_t val);

/* ================= PAGE CONTROL ================= */
void LCD_SetPage(uint8_t page);
void LCD_NextPage(void);
uint8_t LCD_GetPage(void);
void LCD_RefreshPage(void);

/* ================= EXTI API ================= */
void LCD_EXTI_Init(uint8_t trigger_edge);
void LCD_SetPageSwitchCallback(void (*callback)(void));
void LCD_Process(void);

#endif
