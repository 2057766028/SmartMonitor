#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

#include "lvgl.h"

extern const lv_font_t UiFont_Text;
extern const lv_font_t UiFont_Number;

void UiDisplay_Init(void);
void UiDisplay_Pump(void);
void UiDisplay_RefreshNow(void);

#endif
