# STM32F103C8T6 标准库学习工程合集

本仓库记录基于 **STM32F103C8T6 蓝色最小系统板（Blue Pill）** 与 **STM32 标准外设库（StdPeriph V3.5）** 的 Keil5 MDK 学习实验工程，涵盖 GPIO、按键消抖、外部中断、ADC 光敏采集、SPI TFT 彩屏驱动、PWM 输出、输入捕获测频及硬件编码器测速等核心外设模块。

---

## 一、硬件平台与通用说明

- **主控芯片**：STM32F103C8T6（ARM Cortex-M3，72 MHz，64 KB Flash / 20 KB SRAM）
- **板载 LED**：`PC13`（低电平点亮，常用于心跳指示或状态反馈）
- **开发环境**：Keil uVision5（MDK-ARM）+ STM32F10x 标准外设库
- **下载与供电注意**：
  - 使用 **ST-Link V2** 烧录与调试（`SWDIO`、`SWCLK`、`GND`、`3.3V`）。
  - 若开发板已通过 USB 供电，ST-Link 仅需连接 `SWDIO`、`SWCLK`、`GND`，**不要同时连接 ST-Link 的 3.3V**；板载 `5V` 排针仅在插入 USB 时有电。
- **常用外设说明**：
  - 四脚轻触按键：接 IO 引脚与 `GND`，代码配置为上拉输入（`GPIO_Mode_IPU`）。
  - 有源蜂鸣器模块（HW-512 / KY-012）：排针 `S + -`，高电平触发，需 `5V` 供电。
  - 光敏电阻传感器模块（HW-486 / KY-018）：三线模拟输出（无数字 DO），接 `3.3V` 走 ADC 读取。
  - 彩屏模块：0.96 寸 80×160 **ST7735S SPI TFT**（8 脚 `GND VCC SCL SDA RES DC CS BLK`），在 `4-1 OLED显示屏` 中以软件 SPI 实现并保持 `OLED_*` 接口兼容。

---

## 二、工程目录与实验接线一览

| 工程目录 | 实验功能说明 | 核心外设 / 驱动方式 | 引脚与硬件接线 |
| :--- | :--- | :--- | :--- |
| `2_1stm32` | 新建工程模板，初始化板载 LED 并保持熄灭（取消注释可点亮） | GPIO 推挽输出 | 板载 LED：`PC13` |
| `3-1 LEd闪烁` | GPIO 推挽输出基础配置 | GPIO 推挽输出 | `PB12` |
| `3-2 蜂鸣器` | IO 端口每 500 ms 周期性高低电平翻转测试 | GPIO 开漏输出（`GPIO_Mode_Out_OD`） | `PA0` |
| `3-4 按键控制LED` | 独立按键消抖检测，每按下一次翻转板载 LED | GPIO 上拉输入 + 推挽输出 | 按键：`PB1` ↔ `GND`<br>LED：板载 `PC13` |
| `3-5 光敏传感器控制蜂鸣器` | 封装了独立按键、LED、高电平触发蜂鸣器与 ADC1 光敏读取驱动（当前 `main.c` 为简化引脚输出测试） | `ADC1` 单次转换（`PA0`）+ GPIO 输出 | 光敏 AO：`PA0`（`3.3V` 供电）<br>蜂鸣器：`PB12`（`5V` 供电）<br>按键：`PB1`、`PB11`；LED：`PA1`、`PA2` |
| `4-1 OLED显示屏` | 0.96 寸 80×160 ST7735S 彩屏字符/字符串/多进制数字显示 + `PC13` 心跳灯（300 ms 闪烁） | 软件模拟 SPI，兼容 `OLED_Init` / `OLED_Show*` 接口 | `SCL→PB11`, `SDA→PB10`, `RES→PB1`<br>`DC→PB0`, `CS→PA7`, `BLK→PA6`<br>`VCC→3.3V`, `GND→GND` |
| `4-2 旋转编码器` | 读取 HW-040 编码器顺/逆时针旋转格数（限幅 `0~100`，Watch 观察 `Encoder_Value`），按压旋钮翻转 `PC13` | `EXTI12/13` 双边沿外部中断 + 格雷码状态机消抖 | `CLK(A)→PB12`, `DT(B)→PB13`, `SW→PB14`<br>`+→3.3V`, `GND→GND` |
| `6-3 PWM驱动LED呼吸灯` | 输出占空比 `0%~100%` 平滑变化的 PWM 波驱动 LED 呼吸渐变 | `TIM2_CH1` PWM1 模式（复用推挽输出） | LED 正极接 `PA0`（串联限流电阻）到 `GND`<br>可选 I2C OLED：`SCL→PB8`, `SDA→PB9` |
| `6-6 输入捕获模式测频率` | `TIM2_CH1` 输出 1000 Hz、50% 占空比方波，`TIM3_CH1` 测周法输入捕获计算频率写入全局变量 `Freq` | `TIM2` PWM 输出 + `TIM3` 输入捕获（Watch 观察 `Freq`） | 用杜邦线直接短接 `PA0 ↔ PA6` |
| `6-8 编码器接口测速` | `TIM3` 硬件编码器接口四倍频计数 + `TIM2` 1 秒定时中断测速，无屏使用 Keil5 Watch 1 观察实时计数值与速度 | `TIM3` 编码器模式（`TI12`）+ `TIM2` 更新中断 | 编码器 A/B 相：`PA6`、`PA7`<br>（若正反转符号相反，对调 `PA6`/`PA7` 接线） |

---

## 三、编译与 Keil5 无屏调试（Watch 1）指南

1. **打开与编译**：双击对应工程目录中的 `Project.uvprojx`（或 `project.uvprojx`），点击 **Rebuild（F7）** 编译，然后通过 ST-Link 下载到开发板。
2. **Keil5 Debug（Watch 1）实时观测变量**（适用于 `4-2`、`6-6`、`6-8` 等带全局观测变量的工程）：
   - 按 **`Ctrl+F5`** 进入 Debug 模式，打开 **`Watch 1`** 窗口，添加全局变量（例如 `6-8` 工程中的 `Speed`、`Encoder_CNT`、`Timer_Tick`）。
   - 按 **`F5`** 全速运行，并在菜单栏勾选 **`View -> Periodic Window Update`** 开启变量实时刷新。
   - 对有符号变量（如 `Speed`、`Encoder_CNT`），在 Watch 1 窗口右键 **取消勾选 `Hexadecimal Display`**，以带符号十进制查看正负数值。

---

## 四、仓库自动化技能（`.agents/skills/`）

工作区内置两个辅助技能脚本，方便命令行自动编译与安全同步到 GitHub：
- `keil-build`：自动探测本机 Keil5 `UV4.exe`，对指定 STM32 工程执行静默增量/全量编译并检查 Error/Warning。
- `stm32-git-sync`：提交前自动检查工作区变更并双重拦截 Keil 编译临时文件（`Objects/`、`Listings/`、`*.axf`、`*.uvguix.*` 等），安全推送至 GitHub。
