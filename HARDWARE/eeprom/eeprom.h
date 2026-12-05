/**
  ******************************************************************************
  * @file    eeprom.h
  * @brief   板载 AT24C02 接口
  ******************************************************************************
  */

#ifndef __EEPROM_H
#define __EEPROM_H

#include "stm32f4xx.h"
#include "board_config.h"

uint8_t EEPROM_Probe(void);
uint8_t EEPROM_Read(uint16_t addr, uint8_t *buf, uint16_t len);
uint8_t EEPROM_Write(uint16_t addr, const uint8_t *buf, uint16_t len);

#endif /* __EEPROM_H */
