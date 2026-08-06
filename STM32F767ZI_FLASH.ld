/* STM32F767ZI 链接脚本（配合 ST 官方 startup_stm32f767xx.s）
 *
 * Flash 2MB @ 0x08000000
 * RAM  512KB @ 0x20000000，实际是三块拼起来的，地址连续：
 *   DTCM  0x20000000 128K  紧耦合，CPU 零等待，**DMA 访问不到**
 *   SRAM1 0x20020000 368K  普通 SRAM，DMA 可用
 *   SRAM2 0x2007C000  16K
 * 以后写 DMA 时注意：缓冲区落在 DTCM 里 DMA 会不工作，
 * 那时候要在这里把 RAM 拆成独立区域，把缓冲区显式放到 SRAM1。
 */
ENTRY(Reset_Handler)

_estack = 0x20080000;      /* 栈顶 = RAM 末尾 */

_Min_Heap_Size  = 0x200;   /* 512B 堆 */
_Min_Stack_Size = 0x800;   /* 2KB 栈 */

MEMORY
{
  FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 2048K
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 512K
}

SECTIONS
{
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } >FLASH

  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    KEEP(*(.init))
    KEEP(*(.fini))
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
  .ARM : {
    __exidx_start = .;
    *(.ARM.exidx*)
    __exidx_end = .;
  } >FLASH

  /* __libc_init_array 会遍历这几个数组去跑 C++ 全局构造 / __attribute__((constructor)) */
  .preinit_array :
  {
    PROVIDE_HIDDEN(__preinit_array_start = .);
    KEEP(*(.preinit_array*))
    PROVIDE_HIDDEN(__preinit_array_end = .);
  } >FLASH

  .init_array :
  {
    PROVIDE_HIDDEN(__init_array_start = .);
    KEEP(*(SORT(.init_array.*)))
    KEEP(*(.init_array*))
    PROVIDE_HIDDEN(__init_array_end = .);
  } >FLASH

  .fini_array :
  {
    PROVIDE_HIDDEN(__fini_array_start = .);
    KEEP(*(SORT(.fini_array.*)))
    KEEP(*(.fini_array*))
    PROVIDE_HIDDEN(__fini_array_end = .);
  } >FLASH

  _sidata = LOADADDR(.data);

  /* 已初始化的全局变量：存在 Flash，启动时由 Reset_Handler 拷到 RAM */
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT>FLASH

  /* 未初始化的全局变量：启动时清零 */
  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM

  /* 只是占位检查：堆栈空间不够会在链接期报错，而不是运行时莫名其妙崩掉 */
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE(end = .);
    PROVIDE(_end = .);
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM

  /* 注意：ST 官方模板这里有一段
   *   /DISCARD/ : { libc.a(*) libm.a(*) libgcc.a(*) }
   * 把整个 C 库丢掉。基础工程看不出问题，但之后接 printf 重定向会踩坑，
   * 所以这里故意不要它。
   */

  .ARM.attributes 0 : { *(.ARM.attributes) }
}
