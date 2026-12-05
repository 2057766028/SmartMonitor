/**
  ******************************************************************************
  * @file    lcd.h
  * @brief   IMT2.8TFTLCD（ILI9341）接口
  ******************************************************************************
  */

#ifndef __LCD_H
#define __LCD_H

#include "stm32f4xx.h"
#include "board_config.h"

/* RGB565 常用色 */
#define LCD_BLACK       0x0000U
#define LCD_WHITE       0xFFFFU
#define LCD_RED         0xF800U
#define LCD_GREEN       0x07E0U
#define LCD_BLUE        0x001FU
#define LCD_YELLOW      0xFFE0U
#define LCD_CYAN        0x07FFU
#define LCD_MAGENTA     0xF81FU
#define LCD_GRAY        0x8410U
#define LCD_DARKGRAY    0x4208U
#define LCD_LIGHTGRAY   0xC618U
#define LCD_ORANGE      0xFD20U
#define LCD_BROWN       0xBC40U

/* 界面配色（深色仪表风格） */
#define UI_BG           0x10A2U     /* 背景深灰蓝 */
#define UI_PANEL        0x1904U     /* 卡片底色   */
#define UI_TITLE_BG     0x01E8U     /* 标题栏 */
#define UI_TEXT         0xEF7DU
#define UI_TEXT_DIM     0x8C71U
#define UI_DARKGRAY     LCD_DARKGRAY
#define UI_ACCENT       0x05FFU
#define UI_WARN         0xFD20U
#define UI_ALARM        0xF800U
#define UI_OK           0x07E0U

uint16_t LCD_ReadID(void);
uint8_t  LCD_Init(void);
uint8_t  LCD_RecoverIfNeeded(void);
void     LCD_BackLight(uint8_t on);

void     LCD_WritePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels);

#endif /* __LCD_H */
