/**
 * @file    startup.c
 * @brief   最小启动文件：中断向量表 + 复位入口（替代 startup_stm32f767xx.s）
 *
 * 用 C 写而不是汇编，是为了看得懂。做的事和 ST 官方启动文件的前半段一样：
 *   1. 向量表放在 Flash 最开头：第 0 项是初始栈指针，第 1 项是复位入口
 *   2. 把 .data 段从 Flash 拷到 RAM，把 .bss 段清零
 *   3. 跳进 main()
 *
 * 各中断处理函数声明成 weak + alias，别处定义同名强符号就能自动覆盖
 * （systick.c 里的 SysTick_Handler 就是这么接管的）。
 */
#include <stdint.h>

/* 这些符号由链接脚本 STM32F767ZI_FLASH.ld 提供 */
extern uint32_t _sidata;   /* .data 在 Flash 中的加载地址 */
extern uint32_t _sdata;    /* .data 在 RAM 中的起止 */
extern uint32_t _edata;
extern uint32_t _sbss;     /* .bss 在 RAM 中的起止 */
extern uint32_t _ebss;
extern uint32_t _estack;   /* 栈顶 */

int  main(void);
void Reset_Handler(void);

/** 没被覆盖的中断进到这里死循环 —— 调试时看到 PC 停在这，就是来了个没处理的中断 */
static void Default_Handler(void)
{
    for (;;) { }
}

void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

/** 向量表，链接脚本用 KEEP() 把它固定在 0x08000000 */
__attribute__((section(".isr_vector"), used))
void (* const g_pfnVectors[])(void) = {
    (void (*)(void))&_estack,   /* 0x00  初始 MSP */
    Reset_Handler,              /* 0x04  复位 */
    NMI_Handler,                /* 0x08 */
    HardFault_Handler,          /* 0x0C */
    MemManage_Handler,          /* 0x10 */
    BusFault_Handler,           /* 0x14 */
    UsageFault_Handler,         /* 0x18 */
    0, 0, 0, 0,                 /* 0x1C~0x28 保留 */
    SVC_Handler,                /* 0x2C */
    DebugMon_Handler,           /* 0x30 */
    0,                          /* 0x34 保留 */
    PendSV_Handler,             /* 0x38 */
    SysTick_Handler,            /* 0x3C */
    /* 0x40 之后是 98 个外设中断，用到 EXTI/USART/DMA 时再往这里加 */
};

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata) {          /* 已初始化的全局变量：Flash -> RAM */
        *dst++ = *src++;
    }

    for (dst = &_sbss; dst < &_ebss; ) {   /* 未初始化的全局变量清零 */
        *dst++ = 0u;
    }

    (void)main();

    for (;;) { }                     /* main 不该返回，真返回了就停这 */
}
