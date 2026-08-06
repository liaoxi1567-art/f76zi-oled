# NUCLEO-F767ZI + SSD1306 OLED

STM32F767ZI 裸 Makefile 工程，HAL 库，模块化组织（参考江科大的代码风格）。
板载三色 LED 跑马灯 + 用户按键切换模式 + OLED 显示运行状态。

## 硬件

| 项 | 说明 |
|---|---|
| 开发板 | NUCLEO-F767ZI（MB1137 Rev B），STM32F767ZIT6，2MB Flash / 512KB RAM |
| 调试器 | 板载 ST-LINK/V2-1 已刷成 **J-Link OB**（SN `000773714317`） |
| 主频 | HSI 16MHz → PLL → **216MHz**（不用 HSE，原因见下） |
| 显示 | SSD1306 128×64 OLED，软件模拟 I2C |

### OLED 接线

四针模块（针序 GND / VDD / SCK / SDA）**直插 CN7 外侧列，从下往上连续四孔**，
这是全板唯一一处 `GND → 3.3V → IO → IO` 连续排布的位置：

| CN7 脚号 | 板上丝印 | 接模块 |
|---|---|---|
| 脚 8 | `GND` | GND |
| 脚 6 | `AVDD` | VDD（3.3V） |
| 脚 4 | `SDA` | **SCK** → PB9 |
| 脚 2 | `SCL` | **SDA** → PB8 |

插的时候 GND 那端朝板子下方（靠 CN10 一侧）。

> **注意丝印是反的**：板上印 `SCL` 的孔插模块的 SDA。这是为了迁就模块自身针序，
> 软件模拟 I2C 不挑引脚。别看着别扭又改回去。

### 板载外设

- LD1 绿 = PB0，LD2 蓝 = PB7，LD3 红 = PB14（高电平点亮）
- B1 用户按键 = PC13（板上已有下拉，**按下为高电平**）
- USART3 = PD8/PD9，经 SB5/SB6 接到调试器虚拟串口

## 目录结构

```
Core/
├── Inc/                        Src/
│   ├── Sysclock.h              ├── Sysclock.c   时钟树 + Cache + 调试支持
│   ├── Delay.h                 ├── Delay.c      DWT 微秒延时
│   ├── LED.h                   ├── LED.c        三个板载 LED
│   ├── Key.h                   ├── Key.c        按键消抖（非阻塞）
│   ├── OLED.h                  ├── OLED.c       SSD1306 驱动
│   ├── OLED_Font.h             ├── main.c       业务逻辑
│   └── stm32f7xx_it.h          └── stm32f7xx_it.c
Reference_baremetal/            重构前的纯寄存器版本，留作对照
```

## 首次克隆后

CubeF7 驱动库没进仓库，需要单独拉（约 244MB）：

```bash
git clone --depth 1 --filter=blob:none --sparse https://github.com/STMicroelectronics/STM32CubeF7.git
cd STM32CubeF7
git sparse-checkout set Drivers
git submodule update --init --depth 1 Drivers/STM32F7xx_HAL_Driver Drivers/CMSIS/Device/ST/STM32F7xx
```

工具链：`arm-none-eabi-gcc`、`JLinkExe`（SEGGER J-Link 软件包）、可选 `openocd`。

## 编译与烧录

```bash
make            # 只编译
make flash      # 编译 + J-Link 烧录 + 运行
make flash-ocd  # 同上，走 OpenOCD（备用）
make monitor    # 串口监视 USART3 @115200
make clean
```

VS Code 里按 **F5** 会自动串起 编译 → 烧录 → 停在 main，带断点、单步和 SVD 寄存器面板。

判断是否真的烧进去了：看日志有没有 `Erasing` / `Programming`。
只有 `Comparing flash ... O.K.` 说明内容没变，J-Link 跳过了写入。

## 踩过的坑

### 1. OLED 写满屏就黑屏 —— I2C 的 t_BUF

`STOP` 到下一个 `START` 之间的总线空闲时间，标准模式要求 **≥4.7µs**，
江科大原版只留了半个周期。不够时从机偶尔漏掉 `START`，后面的数据字节被
当成命令解释，撞上 `0xAE` 就直接关显示 —— 内容还在显存里但一片黑，
而且写得越密集越容易触发。

修法在 `OLED_I2C_Stop()` 末尾把空闲时间改成 3 个半周期。

### 2. 移植自 F103 时必须补位延时

原版 SCL 拉高拉低之间没有任何延时，靠 F103@72MHz 下 `HAL_GPIO_WritePin`
的执行时间凑"天然延时"。F767 跑 216MHz 还开了 I-Cache 和 ART，
同样的代码 SCL 会快好几倍，冲出 SSD1306 的时序范围。

`OLED_HalfPeriodUs` 是运行时变量，调试时可以直接在监视窗口改，不用重编译。

### 3. OpenOCD 烧录 SWD 掉线

`stm32f7x.cfg` 在 `reset-init` 里把 SWD 时钟拉到 8MHz，但芯片复位后跑
HSI 16MHz，SWD 必须 ≤ F_CPU/6 ≈ 2.6MHz。表现是刷屏 `Read data parity mismatch`。
工程里的 `openocd.cfg` 在 `reset-end` 把速度钳回 1800kHz。

### 4. 时钟为什么用 HSI 不用 HSE

板上 X3 晶振空贴，HSE 的 8MHz 来自 ST-LINK 那颗 MCU 的 MCO 输出。
这块板的 ST-LINK 已被刷成 J-Link OB，MCO 还在不在没保证，所以直接用片内 HSI。

### 5. F7 上 216MHz 的三个必做项

顺序错了直接死机：VOS 设成 Scale 1 → 使能 **Over-drive**（F7 独有，F4 没有）
→ Flash 等待周期给 7 个。见 `Sysclock.c`。

### 6. 调试相关

- 主循环里用 `__WFI()` 会让 OpenOCD 连不上（报 `Cortex-M PARTNO 0x0 is unrecognized`），
  J-Link 从睡眠态挂起读到的 PC 也不可靠。学习阶段不用它。
- `OLED_Ready` 是全局非 static 变量，F5 后加到监视窗口就能看屏接没接上。
- D-Cache 已开启。**以后用 DMA 时收发缓冲区必须做 Cache 维护**，
  或者用 MPU 设成 non-cacheable —— 这是 F103 上完全不存在的坑。

## 参考资料

- **RM0410** STM32F76xxx/F77xxx 参考手册
- **UM1974** STM32 Nucleo-144 板级手册（引脚表、焊桥表）
- **MB1137 原理图** 在产品页的 CAD Resources 标签下单独发布，
  2020 年 8 月起已从 UM1974 里移除
- **AN4667** F7 系统架构与性能（TCM/Cache/ART）
- **AN4839** L1 Cache 使用指南
