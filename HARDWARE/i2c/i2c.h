/**
  ******************************************************************************
  * @file    i2c.h
  * @brief   I2C1 硬件驱动接口（OLED / MPU6050 共用）
  ******************************************************************************
  */

#ifndef __I2C_H
#define __I2C_H

#include "stm32f4xx.h"
#include "board_config.h"

/* 返回值：0 表示成功，非 0 为错误码，便于上层记录故障 */
#define I2C_OK              0U
#define I2C_ERR_PARAM       1U
#define I2C_ERR_BUSY        2U
#define I2C_ERR_START       3U
#define I2C_ERR_ADDR        4U      /* 从机 NACK：地址错或器件未接 */
#define I2C_ERR_TX          5U
#define I2C_ERR_RX          6U
#define I2C_ERR_TIMEOUT     7U

uint8_t I2C_BusInit(void);
uint8_t I2C_BusLock(uint32_t timeout_ms);
void    I2C_BusUnlock(void);

uint8_t I2C_Write(uint8_t addr7, const uint8_t *buf, uint16_t len);
uint8_t I2C_WriteReg(uint8_t addr7, uint8_t reg, const uint8_t *buf, uint16_t len);
uint8_t I2C_WriteRegByte(uint8_t addr7, uint8_t reg, uint8_t val);
uint8_t I2C_ReadReg(uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len);
uint8_t I2C_ReadRegByte(uint8_t addr7, uint8_t reg, uint8_t *val);
uint8_t I2C_Probe(uint8_t addr7);

#endif /* __I2C_H */
