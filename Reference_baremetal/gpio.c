#include "gpio.h"

/* 两位一个字段的通用改写：MODER / OSPEEDR / PUPDR 都是这个套路 */
static inline void write_2bit_field(volatile uint32_t *reg, uint8_t pin, uint32_t value)
{
    const uint32_t shift = (uint32_t)pin * 2u;
    uint32_t tmp = *reg;
    tmp &= ~(3UL << shift);
    tmp |= (value & 3UL) << shift;
    *reg = tmp;
}

void gpio_clock_enable(GPIO_TypeDef *port)
{
    /* GPIOA=0x40020000, 之后每个端口 +0x400，正好对应 AHB1ENR 的 bit0..bit7 */
    const uint32_t index = ((uint32_t)port - GPIOA_BASE) / 0x400UL;

    RCC->AHB1ENR |= (1UL << index);
    (void)RCC->AHB1ENR;   /* 读回一次，保证时钟真正生效后才去写外设寄存器 */
}

void gpio_config(GPIO_TypeDef *port, uint8_t pin, const gpio_cfg_t *cfg)
{
    gpio_clock_enable(port);

    write_2bit_field(&port->PUPDR,   pin, (uint32_t)cfg->pull);
    write_2bit_field(&port->OSPEEDR, pin, (uint32_t)cfg->speed);

    if (cfg->otype == GPIO_OTYPE_OD) {
        port->OTYPER |= (1UL << pin);
    } else {
        port->OTYPER &= ~(1UL << pin);
    }

    if (cfg->mode == GPIO_MODE_AF) {
        /* AFR[0] 管 pin0~7，AFR[1] 管 pin8~15，每个引脚 4bit */
        const uint8_t  idx   = pin >> 3;
        const uint32_t shift = (uint32_t)(pin & 7u) * 4u;
        uint32_t tmp = port->AFR[idx];
        tmp &= ~(0xFUL << shift);
        tmp |= ((uint32_t)cfg->af & 0xFUL) << shift;
        port->AFR[idx] = tmp;
    }

    /* MODER 放最后写：前面配置就位后再切换模式，避免中间态在引脚上抖一下 */
    write_2bit_field(&port->MODER, pin, (uint32_t)cfg->mode);
}
