/**
  ******************************************************************************
  * @file    lcd.c
  * @brief   IMT2.8TFTLCD 驱动（ILI9341，FSMC 16 位 8080，320x240 横屏）
  * @note    1. FSMC 片选 NE4，RS 由 A12 区分：写 0x6C000000=命令，0x6C002000=数据
  *          2. 字库为行优先位压缩，绘制时按位置位，支持 8x16 ASCII / 16x16 汉字
  *             / 16x32 大号数字
  *          3. 背光由 PF10 控制（高电平点亮）
  ******************************************************************************
  */

#include "lcd.h"
#include "delay.h"

static uint8_t s_can_check_panel;
static uint8_t s_bad_checks;

/*------------------------------------------------------------------------------
 * 底层读写
 *----------------------------------------------------------------------------*/
static void lcd_wr_cmd(uint8_t cmd)  { LCD_CMD_ADDR  = cmd; }
static void lcd_wr_data(uint16_t d)  { LCD_DATA_ADDR = d; }
static uint16_t lcd_rd_data(void)    { return LCD_DATA_ADDR; }

static uint8_t lcd_read_register(uint8_t cmd)
{
    lcd_wr_cmd(cmd);
    (void)lcd_rd_data();
    return (uint8_t)lcd_rd_data();
}

static uint8_t lcd_panel_ready(void)
{
    return (lcd_read_register(0x0A) & 0xFCU) == 0x9CU &&
           (lcd_read_register(0x0B) & 0xFCU) == LCD_MADCTL_VAL &&
           (lcd_read_register(0x0C) & 0x07U) == 0x05U;
}

static void lcd_set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    lcd_wr_cmd(0x2A);
    lcd_wr_data((uint16_t)(x0 >> 8)); lcd_wr_data((uint16_t)(x0 & 0xFF));
    lcd_wr_data((uint16_t)(x1 >> 8)); lcd_wr_data((uint16_t)(x1 & 0xFF));

    lcd_wr_cmd(0x2B);
    lcd_wr_data((uint16_t)(y0 >> 8)); lcd_wr_data((uint16_t)(y0 & 0xFF));
    lcd_wr_data((uint16_t)(y1 >> 8)); lcd_wr_data((uint16_t)(y1 & 0xFF));

    lcd_wr_cmd(0x2C);
}

static void lcd_fill(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    uint32_t n;

    if (x0 >= LCD_WIDTH || y0 >= LCD_HEIGHT) { return; }
    if (x1 >= LCD_WIDTH)  { x1 = LCD_WIDTH - 1U; }
    if (y1 >= LCD_HEIGHT) { y1 = LCD_HEIGHT - 1U; }
    if (x0 > x1 || y0 > y1) { return; }

    lcd_set_window(x0, y0, x1, y1);
    n = (uint32_t)(x1 - x0 + 1U) * (uint32_t)(y1 - y0 + 1U);
    while (n--) { lcd_wr_data(color); }
}

void LCD_WritePixels(uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *pixels)
{
    uint32_t count;
    if (w == 0U || h == 0U || (uint32_t)x + w > LCD_WIDTH || (uint32_t)y + h > LCD_HEIGHT) { return; }
    lcd_set_window(x, y, (uint16_t)(x + w - 1U), (uint16_t)(y + h - 1U));
    count = (uint32_t)w * h;
    while (count-- != 0U) { lcd_wr_data(*pixels++); }
}

static void lcd_backlight_gpio_init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_AHB1PeriphClockCmd(LCD_BL_GPIO_CLK, ENABLE);
    gpio.GPIO_Pin   = LCD_BL_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_Init(LCD_BL_GPIO_PORT, &gpio);
    GPIO_ResetBits(LCD_BL_GPIO_PORT, LCD_BL_GPIO_PIN);
}

void LCD_BackLight(uint8_t on)
{
    if (on) { GPIO_SetBits(LCD_BL_GPIO_PORT, LCD_BL_GPIO_PIN); }
    else    { GPIO_ResetBits(LCD_BL_GPIO_PORT, LCD_BL_GPIO_PIN); }
}

/**
  * @brief  读 ILI9341 ID（0x9341 表示识别成功）
  */
uint16_t LCD_ReadID(void)
{
    uint16_t id = 0;

    lcd_wr_cmd(0xD3);
    (void)lcd_rd_data();                 /* dummy */
    (void)lcd_rd_data();                 /* 0x00  */
    id = (uint16_t)(lcd_rd_data() << 8);
    id |= (uint16_t)(lcd_rd_data() & 0xFF);

    return id;
}

/**
  * @brief  ILI9341 初始化
  * @retval 0 成功；1 读到未知 ID（仍尝试按 ILI9341 初始化）
  */
uint8_t LCD_Init(void)
{
    uint16_t id;
    uint8_t  ret = 0;

    lcd_backlight_gpio_init();

    /* 硬件复位：RESET 由板载复位电路提供，这里做软复位 */
    lcd_wr_cmd(0x01);
    delay_ms(120U);

    id = LCD_ReadID();
    if (id != 0x9341U) { ret = 1; }

    lcd_wr_cmd(0xCF); lcd_wr_data(0x00); lcd_wr_data(0xC1); lcd_wr_data(0x30);
    lcd_wr_cmd(0xED); lcd_wr_data(0x64); lcd_wr_data(0x03); lcd_wr_data(0x12); lcd_wr_data(0x81);
    lcd_wr_cmd(0xE8); lcd_wr_data(0x85); lcd_wr_data(0x00); lcd_wr_data(0x78);
    lcd_wr_cmd(0xCB); lcd_wr_data(0x39); lcd_wr_data(0x2C); lcd_wr_data(0x00);
    lcd_wr_data(0x34); lcd_wr_data(0x02);
    lcd_wr_cmd(0xF7); lcd_wr_data(0x20);
    lcd_wr_cmd(0xEA); lcd_wr_data(0x00); lcd_wr_data(0x00);
    /* Power control */
    lcd_wr_cmd(0xC0); lcd_wr_data(0x1B);
    lcd_wr_cmd(0xC1); lcd_wr_data(0x12);
    lcd_wr_cmd(0xC5); lcd_wr_data(0x30); lcd_wr_data(0x30);
    lcd_wr_cmd(0xC7); lcd_wr_data(0x9C);
    /* 显存访问方向 + 16 位色 */
    lcd_wr_cmd(0x36); lcd_wr_data(LCD_MADCTL_VAL);
    lcd_wr_cmd(0x3A); lcd_wr_data(0x55);
    /* 帧率 + 伽马 */
    lcd_wr_cmd(0xB1); lcd_wr_data(0x00); lcd_wr_data(0x15);
    lcd_wr_cmd(0xB6); lcd_wr_data(0x0A); lcd_wr_data(0xA2);
    lcd_wr_cmd(0xF2); lcd_wr_data(0x00);
    lcd_wr_cmd(0x26); lcd_wr_data(0x01);
    lcd_wr_cmd(0xE0);
    lcd_wr_data(0x0F); lcd_wr_data(0x22); lcd_wr_data(0x1C); lcd_wr_data(0x1B);
    lcd_wr_data(0x08); lcd_wr_data(0x0F); lcd_wr_data(0x28); lcd_wr_data(0x34);
    lcd_wr_data(0x44); lcd_wr_data(0x07); lcd_wr_data(0x0D); lcd_wr_data(0x0E);
    lcd_wr_data(0x0F); lcd_wr_data(0x10); lcd_wr_data(0x0F);
    lcd_wr_cmd(0xE1);
    lcd_wr_data(0x0F); lcd_wr_data(0x1B); lcd_wr_data(0x1A); lcd_wr_data(0x0B);
    lcd_wr_data(0x0E); lcd_wr_data(0x08); lcd_wr_data(0x3E); lcd_wr_data(0x44);
    lcd_wr_data(0x4A); lcd_wr_data(0x09); lcd_wr_data(0x0E); lcd_wr_data(0x0F);
    lcd_wr_data(0x10); lcd_wr_data(0x14); lcd_wr_data(0x0F);

    lcd_wr_cmd(0x11);       /* Sleep Out */
    delay_ms(120U);
    lcd_wr_cmd(0x29);       /* Display On */
    delay_ms(25U);         /* 等待显示开启命令在垂直同步时生效 */

    lcd_fill(0, 0, LCD_WIDTH - 1U, LCD_HEIGHT - 1U, UI_BG);
    LCD_BackLight(1);

    s_can_check_panel = (ret == 0U && lcd_panel_ready()) ? 1U : 0U;
    s_bad_checks = 0U;
    return ret;
}

/* 仅由显示任务周期调用，避免在绘图中间打断显存写入。 */
uint8_t LCD_RecoverIfNeeded(void)
{
    if (!s_can_check_panel) { return 0U; }
    if (lcd_panel_ready())
    {
        s_bad_checks = 0U;
        return 0U;
    }

    if (++s_bad_checks < 3U) { return 0U; }
    (void)LCD_Init();
    /* 曾成功读取过状态，恢复失败时继续在后续检查周期重试。 */
    s_can_check_panel = 1U;
    return 1U;
}
