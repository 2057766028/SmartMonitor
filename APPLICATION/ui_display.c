#include "ui_display.h"
#include "lcd.h"
#include "lcd_font.h"

#define DRAW_ROWS 12U

static lv_color_t s_pixels[LCD_WIDTH * DRAW_ROWS];
static lv_disp_draw_buf_t s_buffer;
static lv_disp_drv_t s_driver;
static uint32_t s_last_cycles;
static uint32_t s_tick_remainder;

static uint16_t lcd_find_cn(const uint8_t *utf8)
{
    uint16_t i;
    for (i = 0; i < LCD_CN_NUM; i++)
    {
        if (LCD_CN_Table[i].utf8[0] == (char)utf8[0] &&
            LCD_CN_Table[i].utf8[1] == (char)utf8[1] &&
            LCD_CN_Table[i].utf8[2] == (char)utf8[2])
        {
            return LCD_CN_Table[i].index;
        }
    }
    return 0xFFFFU;
}

static int16_t lcd_find_big(char ch)
{
    const char *p = LCD_BIG_STR;
    int16_t i = 0;
    while (*p)
    {
        if (*p == ch) { return i; }
        p++; i++;
    }
    return -1;
}

static const uint8_t *glyph_data(uint32_t codepoint, uint8_t large, uint8_t *width, uint8_t *height)
{
    uint8_t utf8[3];
    int16_t big;
    uint16_t index;
    if (large && codepoint < 0x80U && (big = lcd_find_big((char)codepoint)) >= 0)
    {
        *width = 16U;
        *height = 32U;
        return &F16X32[(uint16_t)big * 64U];
    }
    *height = 16U;
    if (codepoint >= 0x20U && codepoint <= 0x7EU)
    {
        *width = 8U;
        return &F8X16[(codepoint - 0x20U) * 16U];
    }
    if (codepoint >= 0x800U && codepoint <= 0xFFFFU)
    {
        utf8[0] = (uint8_t)(0xE0U | (codepoint >> 12));
        utf8[1] = (uint8_t)(0x80U | ((codepoint >> 6) & 0x3FU));
        utf8[2] = (uint8_t)(0x80U | (codepoint & 0x3FU));
        index = lcd_find_cn(utf8);
        if (index != 0xFFFFU)
        {
            *width = 16U;
            return &F16X16[index * 32U];
        }
    }
    *width = 8U;
    return &F8X16[('?' - 0x20U) * 16U];
}

static const uint8_t *glyph_bitmap(const lv_font_t *font, uint32_t codepoint)
{
    uint8_t width, height;
    return glyph_data(codepoint, font == &UiFont_Number, &width, &height);
}

static bool glyph_descriptor(const lv_font_t *font, lv_font_glyph_dsc_t *glyph,
                            uint32_t codepoint, uint32_t next)
{
    uint8_t width, height;
    (void)next;
    if (codepoint < 0x20U) { return false; }
    (void)glyph_data(codepoint, font == &UiFont_Number, &width, &height);
    glyph->adv_w = width;
    glyph->box_w = width;
    glyph->box_h = height;
    glyph->ofs_x = 0;
    glyph->ofs_y = 0;
    glyph->bpp = 1U;
    glyph->is_placeholder = false;
    return true;
}

const lv_font_t UiFont_Text = {
    .get_glyph_dsc = glyph_descriptor,
    .get_glyph_bitmap = glyph_bitmap,
    .line_height = 16,
    .base_line = 0
};

const lv_font_t UiFont_Number = {
    .get_glyph_dsc = glyph_descriptor,
    .get_glyph_bitmap = glyph_bitmap,
    .line_height = 32,
    .base_line = 0
};

static void flush_pixels(lv_disp_drv_t *driver, const lv_area_t *area, lv_color_t *pixels)
{
    LCD_WritePixels((uint16_t)area->x1, (uint16_t)area->y1,
                    (uint16_t)lv_area_get_width(area), (uint16_t)lv_area_get_height(area),
                    (const uint16_t *)pixels);
    lv_disp_flush_ready(driver);
}

void UiDisplay_Init(void)
{
    lv_init();
    lv_disp_draw_buf_init(&s_buffer, s_pixels, NULL, LCD_WIDTH * DRAW_ROWS);
    lv_disp_drv_init(&s_driver);
    s_driver.hor_res = LCD_WIDTH;
    s_driver.ver_res = LCD_HEIGHT;
    s_driver.draw_buf = &s_buffer;
    s_driver.flush_cb = flush_pixels;
    if (lv_disp_drv_register(&s_driver) == NULL) { LV_ASSERT(false); }
    s_last_cycles = DWT->CYCCNT;
}

static void advance_tick(void)
{
    uint32_t cycles = DWT->CYCCNT;
    uint32_t elapsed = cycles - s_last_cycles;
    uint32_t cycles_per_ms = SystemCoreClock / 1000U;

    s_last_cycles = cycles;
    s_tick_remainder += elapsed % cycles_per_ms;
    lv_tick_inc(elapsed / cycles_per_ms + s_tick_remainder / cycles_per_ms);
    s_tick_remainder %= cycles_per_ms;
}

void UiDisplay_Pump(void)
{
    advance_tick();
    (void)lv_timer_handler();
}

void UiDisplay_RefreshNow(void)
{
    advance_tick();
    lv_refr_now(NULL);
}
