/**
 * @file    stm32f767.h
 * @brief   STM32F767 最小寄存器映射（手写的精简版 CMSIS）
 *
 * 用 struct 描述外设寄存器块，是 CMSIS 的标准做法：
 * 结构体成员的偏移量天然对应 RM0410 里的寄存器偏移，
 * 比一堆 (*(volatile uint32_t *)(BASE + 0x30)) 好读也好维护。
 */
#ifndef STM32F767_H
#define STM32F767_H

#include <stdint.h>

/* ===================== 外设结构体 ===================== */

/** GPIO 端口 —— RM0410 第 6 章 */
typedef struct {
    volatile uint32_t MODER;    /*!< 0x00 端口模式:  00=输入 01=输出 10=复用 11=模拟 */
    volatile uint32_t OTYPER;   /*!< 0x04 输出类型:  0=推挽 1=开漏                   */
    volatile uint32_t OSPEEDR;  /*!< 0x08 输出速度                                    */
    volatile uint32_t PUPDR;    /*!< 0x0C 上下拉:    00=无 01=上拉 10=下拉            */
    volatile uint32_t IDR;      /*!< 0x10 输入数据（只读）                            */
    volatile uint32_t ODR;      /*!< 0x14 输出数据                                    */
    volatile uint32_t BSRR;     /*!< 0x18 置位/复位: 低16位置1，高16位清0（原子操作）  */
    volatile uint32_t LCKR;     /*!< 0x1C 配置锁定                                    */
    volatile uint32_t AFR[2];   /*!< 0x20/0x24 复用功能 AFRL/AFRH，每引脚 4bit 选 AF0~15 */
} GPIO_TypeDef;

/** 复位与时钟控制 —— RM0410 第 5 章 */
typedef struct {
    volatile uint32_t CR;            /*!< 0x00 */
    volatile uint32_t PLLCFGR;       /*!< 0x04 */
    volatile uint32_t CFGR;          /*!< 0x08 */
    volatile uint32_t CIR;           /*!< 0x0C */
    volatile uint32_t AHB1RSTR;      /*!< 0x10 */
    volatile uint32_t AHB2RSTR;      /*!< 0x14 */
    volatile uint32_t AHB3RSTR;      /*!< 0x18 */
    uint32_t          RESERVED0;     /*!< 0x1C */
    volatile uint32_t APB1RSTR;      /*!< 0x20 */
    volatile uint32_t APB2RSTR;      /*!< 0x24 */
    uint32_t          RESERVED1[2];  /*!< 0x28 */
    volatile uint32_t AHB1ENR;       /*!< 0x30 注意：F7 的 GPIO 挂在 AHB1，不是 F103 的 APB2 */
    volatile uint32_t AHB2ENR;       /*!< 0x34 */
    volatile uint32_t AHB3ENR;       /*!< 0x38 */
    uint32_t          RESERVED2;     /*!< 0x3C */
    volatile uint32_t APB1ENR;       /*!< 0x40 */
    volatile uint32_t APB2ENR;       /*!< 0x44 */
} RCC_TypeDef;

/** SysTick —— Cortex-M7 内核外设，和 M3 完全一样，见 PM0253 */
typedef struct {
    volatile uint32_t CTRL;   /*!< 0x00 bit0=使能 bit1=开中断 bit2=用内核时钟 bit16=计到0标志 */
    volatile uint32_t LOAD;   /*!< 0x04 重装载值（24bit） */
    volatile uint32_t VAL;    /*!< 0x08 当前值，写任意值清零 */
    volatile uint32_t CALIB;  /*!< 0x0C 校准值 */
} SysTick_TypeDef;

/* ===================== 基地址 ===================== */

#define PERIPH_BASE       0x40000000UL
#define AHB1PERIPH_BASE   (PERIPH_BASE + 0x00020000UL)

#define GPIOA_BASE        (AHB1PERIPH_BASE + 0x0000UL)
#define GPIOB_BASE        (AHB1PERIPH_BASE + 0x0400UL)
#define GPIOC_BASE        (AHB1PERIPH_BASE + 0x0800UL)
#define GPIOD_BASE        (AHB1PERIPH_BASE + 0x0C00UL)
#define GPIOE_BASE        (AHB1PERIPH_BASE + 0x1000UL)
#define GPIOF_BASE        (AHB1PERIPH_BASE + 0x1400UL)
#define GPIOG_BASE        (AHB1PERIPH_BASE + 0x1800UL)
#define GPIOH_BASE        (AHB1PERIPH_BASE + 0x1C00UL)
#define RCC_BASE          (AHB1PERIPH_BASE + 0x3800UL)
#define SYSTICK_BASE      0xE000E010UL

#define GPIOA   ((GPIO_TypeDef *)GPIOA_BASE)
#define GPIOB   ((GPIO_TypeDef *)GPIOB_BASE)
#define GPIOC   ((GPIO_TypeDef *)GPIOC_BASE)
#define GPIOD   ((GPIO_TypeDef *)GPIOD_BASE)
#define GPIOE   ((GPIO_TypeDef *)GPIOE_BASE)
#define GPIOF   ((GPIO_TypeDef *)GPIOF_BASE)
#define GPIOG   ((GPIO_TypeDef *)GPIOG_BASE)
#define GPIOH   ((GPIO_TypeDef *)GPIOH_BASE)
#define RCC     ((RCC_TypeDef *)RCC_BASE)
#define SysTick ((SysTick_TypeDef *)SYSTICK_BASE)

/* ===================== 常用位定义 ===================== */

#define RCC_AHB1ENR_GPIOAEN   (1UL << 0)
#define RCC_AHB1ENR_GPIOBEN   (1UL << 1)
#define RCC_AHB1ENR_GPIOCEN   (1UL << 2)
#define RCC_AHB1ENR_GPIODEN   (1UL << 3)

#define SYSTICK_CTRL_ENABLE     (1UL << 0)
#define SYSTICK_CTRL_TICKINT    (1UL << 1)
#define SYSTICK_CTRL_CLKSOURCE  (1UL << 2)

/** 复位后系统时钟 = HSI 16MHz（还没配 PLL） */
#define HSI_FREQ_HZ  16000000UL

/* ===================== 内核指令 ===================== */

#define __NOP()   __asm volatile ("nop")
#define __WFI()   __asm volatile ("wfi")
#define __DSB()   __asm volatile ("dsb 0xF" ::: "memory")

#endif /* STM32F767_H */
