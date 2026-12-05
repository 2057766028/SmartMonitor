/**
  ******************************************************************************
  * @file    i2c.c
  * @brief   I2C1 硬件驱动（主机轮询模式 + 超时保护 + 总线死锁恢复 + RTOS 互斥）
  * @note    OLED 与 MPU6050 共用 PB6/PB7；所有事务必须通过 I2C_BusLock() 保护。
  *          本驱动不使用 DMA / 中断，事务时间短（<= 1ms），阻塞可接受。
  ******************************************************************************
  */

#include "i2c.h"
#include "delay.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define I2C_TIMEOUT_LOOP        20000U      /* 单次等待的最大轮询次数 */
#define I2C_RECOVER_CLOCKS      9U          /* 总线恢复时钟脉冲数       */

static SemaphoreHandle_t s_i2c_mutex = NULL;

/*------------------------------------------------------------------------------
 * 内部工具
 *----------------------------------------------------------------------------*/
static uint8_t i2c_ok_flag(uint32_t flag, uint32_t timeout)
{
    while (I2C_GetFlagStatus(I2C_INSTANCE, flag) == RESET)
    {
        if (timeout-- == 0U) { return 0U; }
    }
    return 1U;
}

static void i2c_clear_addr_flag(void)
{
    volatile uint32_t dummy;
    dummy = I2C_INSTANCE->SR1;
    dummy = I2C_INSTANCE->SR2;
    (void)dummy;
}

/**
  * @brief  总线死锁恢复：从机把 SDA 拉低时，手动打 9 个 SCL 脉冲并用 STOP 释放总线
  */
static void i2c_bus_recover(void)
{
    GPIO_InitTypeDef gpio;
    uint8_t i;

    I2C_Cmd(I2C_INSTANCE, DISABLE);

    /* 切换为普通开漏输出，手动产生时钟 */
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_OUT;
    gpio.GPIO_OType = GPIO_OType_OD;
    gpio.GPIO_PuPd  = GPIO_PuPd_UP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_GPIO_PORT, &gpio);

    GPIO_SetBits(I2C_GPIO_PORT, I2C_SDA_PIN);
    for (i = 0; i < I2C_RECOVER_CLOCKS; i++)
    {
        GPIO_ResetBits(I2C_GPIO_PORT, I2C_SCL_PIN);
        delay_us(5);
        GPIO_SetBits(I2C_GPIO_PORT, I2C_SCL_PIN);
        delay_us(5);
    }
    /* 手动 STOP：SCL 高时 SDA 由低变高 */
    GPIO_ResetBits(I2C_GPIO_PORT, I2C_SDA_PIN);
    delay_us(5);
    GPIO_SetBits(I2C_GPIO_PORT, I2C_SCL_PIN);
    delay_us(5);
    GPIO_SetBits(I2C_GPIO_PORT, I2C_SDA_PIN);
    delay_us(5);

    /* 恢复为复用开漏 */
    gpio.GPIO_Mode = GPIO_Mode_AF;
    gpio.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(I2C_GPIO_PORT, &gpio);
    GPIO_PinAFConfig(I2C_GPIO_PORT, I2C_SCL_PINSOURCE, I2C_GPIO_AF);
    GPIO_PinAFConfig(I2C_GPIO_PORT, I2C_SDA_PINSOURCE, I2C_GPIO_AF);

    I2C_Cmd(I2C_INSTANCE, ENABLE);
}

/**
  * @brief  I2C1 初始化（400kHz 快速模式）
  */
uint8_t I2C_BusInit(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    I2C_InitTypeDef   I2C_InitStructure;

    RCC_AHB1PeriphClockCmd(I2C_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(I2C_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = I2C_SCL_PIN | I2C_SDA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;     /* I2C 必须开漏 */
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;      /* 模块自带 4.7k 上拉，内部上拉仅兜底 */
    GPIO_Init(I2C_GPIO_PORT, &GPIO_InitStructure);

    GPIO_PinAFConfig(I2C_GPIO_PORT, I2C_SCL_PINSOURCE, I2C_GPIO_AF);
    GPIO_PinAFConfig(I2C_GPIO_PORT, I2C_SDA_PINSOURCE, I2C_GPIO_AF);

    I2C_DeInit(I2C_INSTANCE);
    I2C_InitStructure.I2C_Mode                = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle           = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1         = 0x30;  /* 主机模式本机地址无实际意义 */
    I2C_InitStructure.I2C_Ack                 = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_InitStructure.I2C_ClockSpeed          = I2C_SPEED_HZ;
    I2C_Init(I2C_INSTANCE, &I2C_InitStructure);

    I2C_Cmd(I2C_INSTANCE, ENABLE);
    I2C_AcknowledgeConfig(I2C_INSTANCE, ENABLE);

    if (s_i2c_mutex == NULL)
    {
        s_i2c_mutex = xSemaphoreCreateMutex();
    }

    return I2C_OK;
}

/**
  * @brief  申请 I2C 总线使用权
  * @param  timeout_ms: 0 表示不等待；调度器未运行时直接返回成功
  * @retval I2C_OK / I2C_ERR_TIMEOUT
  */
uint8_t I2C_BusLock(uint32_t timeout_ms)
{
    if (s_i2c_mutex == NULL) { return I2C_OK; }
    if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) { return I2C_OK; }
    return (xSemaphoreTake(s_i2c_mutex, pdMS_TO_TICKS(timeout_ms)) == pdTRUE) ? I2C_OK : I2C_ERR_TIMEOUT;
}

void I2C_BusUnlock(void)
{
    if (s_i2c_mutex == NULL) { return; }
    if (xTaskGetSchedulerState() != taskSCHEDULER_RUNNING) { return; }
    xSemaphoreGive(s_i2c_mutex);
}

/**
  * @brief  等待总线空闲，必要时执行恢复
  */
static uint8_t i2c_wait_idle(void)
{
    uint32_t to = I2C_TIMEOUT_LOOP;

    while (I2C_GetFlagStatus(I2C_INSTANCE, I2C_FLAG_BUSY) != RESET)
    {
        if (to-- == 0U)
        {
            i2c_bus_recover();
            return I2C_ERR_BUSY;
        }
    }
    return I2C_OK;
}

/**
  * @brief  发送起始条件 + 从机地址
  */
static uint8_t i2c_start(uint8_t addr7, uint8_t direction)
{
    uint8_t ret;

    ret = i2c_wait_idle();
    if (ret != I2C_OK) { return ret; }

    I2C_GenerateSTART(I2C_INSTANCE, ENABLE);
    if (!i2c_ok_flag(I2C_FLAG_SB, I2C_TIMEOUT_LOOP))
    {
        I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
        return I2C_ERR_START;
    }

    I2C_Send7bitAddress(I2C_INSTANCE, (uint8_t)(addr7 << 1), direction);
    if (!i2c_ok_flag(I2C_FLAG_ADDR, I2C_TIMEOUT_LOOP))
    {
        /* 从机无应答：此处多为 NACK（地址错误或器件未接） */
        I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
        return I2C_ERR_ADDR;
    }

    i2c_clear_addr_flag();
    return I2C_OK;
}

/**
  * @brief  向从机连续写数据
  */
uint8_t I2C_Write(uint8_t addr7, const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint8_t  ret;

    if (buf == NULL || len == 0U) { return I2C_ERR_PARAM; }

    ret = i2c_start(addr7, I2C_Direction_Transmitter);
    if (ret != I2C_OK) { return ret; }

    for (i = 0; i < len; i++)
    {
        if (!i2c_ok_flag(I2C_FLAG_TXE, I2C_TIMEOUT_LOOP))
        {
            I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
            return I2C_ERR_TX;
        }
        I2C_SendData(I2C_INSTANCE, buf[i]);
    }

    if (!i2c_ok_flag(I2C_FLAG_BTF, I2C_TIMEOUT_LOOP))
    {
        I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
        return I2C_ERR_TX;
    }
    I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
    return I2C_OK;
}

/**
  * @brief  写寄存器：START + 地址 + 寄存器号 + 数据
  */
uint8_t I2C_WriteReg(uint8_t addr7, uint8_t reg, const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    uint8_t  ret;

    ret = i2c_start(addr7, I2C_Direction_Transmitter);
    if (ret != I2C_OK) { return ret; }

    if (!i2c_ok_flag(I2C_FLAG_TXE, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_TX; }
    I2C_SendData(I2C_INSTANCE, reg);

    for (i = 0; i < len; i++)
    {
        if (!i2c_ok_flag(I2C_FLAG_TXE, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_TX; }
        I2C_SendData(I2C_INSTANCE, buf[i]);
    }

    if (!i2c_ok_flag(I2C_FLAG_BTF, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_TX; }
    I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
    return I2C_OK;
}

/**
  * @brief  读寄存器：写寄存器号 -> 重复起始 -> 连续读 len 字节
  * @note   len 支持 1~255；len==2 采用 BTF 特殊时序，避免多发时钟
  */
uint8_t I2C_ReadReg(uint8_t addr7, uint8_t reg, uint8_t *buf, uint16_t len)
{
    uint16_t remain;
    uint8_t  ret;

    if (buf == NULL || len == 0U) { return I2C_ERR_PARAM; }

    /* 1. 发送寄存器地址 */
    ret = i2c_start(addr7, I2C_Direction_Transmitter);
    if (ret != I2C_OK) { return ret; }

    if (!i2c_ok_flag(I2C_FLAG_TXE, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_TX; }
    I2C_SendData(I2C_INSTANCE, reg);
    if (!i2c_ok_flag(I2C_FLAG_BTF, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_TX; }

    /* 2. 重复起始 + 读方向 */
    I2C_GenerateSTART(I2C_INSTANCE, ENABLE);
    if (!i2c_ok_flag(I2C_FLAG_SB, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_START; }
    I2C_Send7bitAddress(I2C_INSTANCE, (uint8_t)(addr7 << 1), I2C_Direction_Receiver);
    if (!i2c_ok_flag(I2C_FLAG_ADDR, I2C_TIMEOUT_LOOP)) { I2C_GenerateSTOP(I2C_INSTANCE, ENABLE); return I2C_ERR_ADDR; }
    i2c_clear_addr_flag();

    /* 3. 接收数据 */
    if (len == 1U)
    {
        I2C_AcknowledgeConfig(I2C_INSTANCE, DISABLE);
        I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
        if (!i2c_ok_flag(I2C_FLAG_RXNE, I2C_TIMEOUT_LOOP))
        {
            I2C_AcknowledgeConfig(I2C_INSTANCE, ENABLE);
            return I2C_ERR_RX;
        }
        buf[0] = I2C_ReceiveData(I2C_INSTANCE);
    }
    else if (len == 2U)
    {
        /* 两字节：等 BTF 后一次取走，随后 NACK + STOP */
        if (!i2c_ok_flag(I2C_FLAG_BTF, I2C_TIMEOUT_LOOP))
        {
            I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
            return I2C_ERR_RX;
        }
        I2C_AcknowledgeConfig(I2C_INSTANCE, DISABLE);
        I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
        buf[0] = I2C_ReceiveData(I2C_INSTANCE);
        buf[1] = I2C_ReceiveData(I2C_INSTANCE);
    }
    else
    {
        remain = len;
        while (remain > 0U)
        {
            /* 剩最后 3 个字节时撤销应答并预置 STOP */
            if (remain == 3U)
            {
                if (!i2c_ok_flag(I2C_FLAG_BTF, I2C_TIMEOUT_LOOP)) { break; }
                I2C_AcknowledgeConfig(I2C_INSTANCE, DISABLE);
                I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
            }
            if (!i2c_ok_flag(I2C_FLAG_RXNE, I2C_TIMEOUT_LOOP))
            {
                I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
                I2C_AcknowledgeConfig(I2C_INSTANCE, ENABLE);
                return I2C_ERR_RX;
            }
            *buf++ = I2C_ReceiveData(I2C_INSTANCE);
            remain--;
        }
    }

    I2C_AcknowledgeConfig(I2C_INSTANCE, ENABLE);
    return I2C_OK;
}

/**
  * @brief  读单个寄存器
  */
uint8_t I2C_ReadRegByte(uint8_t addr7, uint8_t reg, uint8_t *val)
{
    return I2C_ReadReg(addr7, reg, val, 1U);
}

/**
  * @brief  写单个寄存器
  */
uint8_t I2C_WriteRegByte(uint8_t addr7, uint8_t reg, uint8_t val)
{
    return I2C_WriteReg(addr7, reg, &val, 1U);
}

/**
  * @brief  探测从机是否存在（仅发地址，不读写数据）
  * @retval I2C_OK 表示有应答
  */
uint8_t I2C_Probe(uint8_t addr7)
{
    uint8_t ret = i2c_start(addr7, I2C_Direction_Transmitter);
    I2C_GenerateSTOP(I2C_INSTANCE, ENABLE);
    return ret;
}
