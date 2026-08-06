/**
 * @file    gpio.h
 * @brief   通用 GPIO 驱动层（不认识板子，只认识引脚）
 */
#ifndef GPIO_H
#define GPIO_H

#include "stm32f767.h"
#include <stdbool.h>

/** MODER 字段，RM0410 6.4.1 */
typedef enum {
    GPIO_MODE_INPUT  = 0u,
    GPIO_MODE_OUTPUT = 1u,
    GPIO_MODE_AF     = 2u,   /*!< 复用功能，还要配 AFR[] */
    GPIO_MODE_ANALOG = 3u,
} gpio_mode_t;

/** OTYPER 字段 */
typedef enum {
    GPIO_OTYPE_PP = 0u,      /*!< 推挽 */
    GPIO_OTYPE_OD = 1u,      /*!< 开漏 */
} gpio_otype_t;

/** OSPEEDR 字段 */
typedef enum {
    GPIO_SPEED_LOW      = 0u,
    GPIO_SPEED_MEDIUM   = 1u,
    GPIO_SPEED_HIGH     = 2u,
    GPIO_SPEED_VERYHIGH = 3u,
} gpio_speed_t;

/** PUPDR 字段 */
typedef enum {
    GPIO_PULL_NONE = 0u,
    GPIO_PULL_UP   = 1u,
    GPIO_PULL_DOWN = 2u,
} gpio_pull_t;

/** 引脚配置描述 */
typedef struct {
    gpio_mode_t  mode;
    gpio_otype_t otype;
    gpio_speed_t speed;
    gpio_pull_t  pull;
    uint8_t      af;         /*!< mode==GPIO_MODE_AF 时有效，取 0~15 */
} gpio_cfg_t;

/**
 * @brief 打开某个 GPIO 端口的时钟（RCC_AHB1ENR 对应位）
 * @note  端口地址每隔 0x400 一个，位号直接由地址算出来，不用写一堆 if
 */
void gpio_clock_enable(GPIO_TypeDef *port);

/**
 * @brief 配置一个引脚
 * @param port  GPIOA ~ GPIOH
 * @param pin   0 ~ 15
 * @param cfg   配置项
 * @note  会自动开该端口时钟
 */
void gpio_config(GPIO_TypeDef *port, uint8_t pin, const gpio_cfg_t *cfg);

/* ---- 读写：全部用 BSRR，写操作是原子的，不需要读改写，也就不用关中断 ---- */

static inline void gpio_set(GPIO_TypeDef *port, uint8_t pin)
{
    port->BSRR = (1UL << pin);            /* 低 16 位：置 1 */
}

static inline void gpio_clear(GPIO_TypeDef *port, uint8_t pin)
{
    port->BSRR = (1UL << (pin + 16u));    /* 高 16 位：清 0 */
}

static inline void gpio_write(GPIO_TypeDef *port, uint8_t pin, bool level)
{
    port->BSRR = level ? (1UL << pin) : (1UL << (pin + 16u));
}

static inline void gpio_toggle(GPIO_TypeDef *port, uint8_t pin)
{
    port->BSRR = (port->ODR & (1UL << pin)) ? (1UL << (pin + 16u)) : (1UL << pin);
}

static inline bool gpio_read(GPIO_TypeDef *port, uint8_t pin)
{
    return (port->IDR & (1UL << pin)) != 0u;
}

#endif /* GPIO_H */
