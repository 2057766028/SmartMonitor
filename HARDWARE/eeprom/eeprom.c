/**
  ******************************************************************************
  * @file    eeprom.c
  * @brief   板载 AT24C02（256B，I2C 0x50）读写，页写 + 写周期等待
  * @note    与 MPU6050 共用 I2C1，所有事务通过 I2C_BusLock 保护。
  ******************************************************************************
  */

#include <stddef.h>
#include "eeprom.h"
#include "i2c.h"
#include "delay.h"

#define EE_LOCK_MS      100U
#define EE_WRITE_CYCLE  6U      /* AT24C02 最大写周期 5ms，取 6ms 余量 */

/**
  * @brief  连续读
  */
uint8_t EEPROM_Read(uint16_t addr, uint8_t *buf, uint16_t len)
{
    uint8_t ret;

    if (buf == NULL || len == 0U || addr >= EEPROM_SIZE_BYTES) { return 1U; }
    if (addr + len > EEPROM_SIZE_BYTES) { len = (uint16_t)(EEPROM_SIZE_BYTES - addr); }

    if (I2C_BusLock(EE_LOCK_MS) != I2C_OK) { return 2U; }
    ret = I2C_ReadReg(EEPROM_I2C_ADDR7, (uint8_t)addr, buf, len);
    I2C_BusUnlock();

    return (ret == I2C_OK) ? 0U : 3U;
}

/**
  * @brief  连续写（内部按 8 字节分页，每页后等待写周期）
  */
uint8_t EEPROM_Write(uint16_t addr, const uint8_t *buf, uint16_t len)
{
    uint16_t done = 0;
    uint16_t chunk;
    uint16_t page_left;
    uint8_t  ret;

    if (buf == NULL || len == 0U || addr >= EEPROM_SIZE_BYTES) { return 1U; }
    if (addr + len > EEPROM_SIZE_BYTES) { len = (uint16_t)(EEPROM_SIZE_BYTES - addr); }

    while (done < len)
    {
        /* 不跨页：本页剩余字节数 */
        page_left = (uint16_t)(EEPROM_PAGE_SIZE - ((addr + done) % EEPROM_PAGE_SIZE));
        chunk = (uint16_t)((len - done < page_left) ? (len - done) : page_left);

        if (I2C_BusLock(EE_LOCK_MS) != I2C_OK) { return 2U; }
        ret = I2C_WriteReg(EEPROM_I2C_ADDR7, (uint8_t)(addr + done), &buf[done], chunk);
        I2C_BusUnlock();

        if (ret != I2C_OK) { return 3U; }

        done = (uint16_t)(done + chunk);
        delay_ms(EE_WRITE_CYCLE);       /* 等待内部写完成 */
    }

    return 0U;
}

/**
  * @brief  探测器件是否存在
  */
uint8_t EEPROM_Probe(void)
{
    uint8_t ret;

    if (I2C_BusLock(EE_LOCK_MS) != I2C_OK) { return 2U; }
    ret = I2C_Probe(EEPROM_I2C_ADDR7);
    I2C_BusUnlock();

    return (ret == I2C_OK) ? 0U : 1U;
}
