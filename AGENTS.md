# MyProject_Mouse Agent 工作规约

STM32F103C8T6 + PAW3395 + USB HID 游戏鼠标，手写复刻工程（非复制代码）。

## 协作规则（最高优先级，必须遵守）

1. **没有用户的主动要求，不能修改任何代码——只给意见、方案讨论、review。**
   - 用户自己写代码，agent 的默认角色是评审和顾问。
   - 仅当用户显式点名委托（如"你帮我改一下""帮我完成一下""你补一下"）时才动手改文件。
   - 被委托修改后，必须在回复中提醒用户：先在 Keil 里对该文件 **File→Reload** 再继续编辑（Keil 旧缓冲保存会覆盖 agent 的修改，已实际发生过）。
2. **git 提交/推送由用户自己做**，agent 不主动 commit/push；用户提交完成后 agent 才更新进度。
3. 编译验证用命令行：`"D:/keil/Arm/UV4/UV4.exe" -b MyProject_Mouse.uvprojx -j0 -o <日志名>`（日志在 MDK-ARM 下生成），退出码 0=无错无警 / 1=有警告 / 2=有错误。**交付门禁：0 错 0 警**。
4. 临时产物（编译日志、检索用的临时脚本/文本）不进 git，收尾时提醒或删除。

## 路径

- 本工程：`F:\A1_file\鼠标\MyProject_Mouse`（独立 git 仓库，origin=github.com/WeCaNnN/stm32_mouse）
- 参考项目：`F:\A1_file\鼠标\stm32_paw3395_mouse\软件\mouse_paw3395`（Li-Dongze 开源工程，可查阅对照，**不复制代码**；其已知缺陷见下"参考工程教训"）
- PAW3395 手册：`F:\A1_file\鼠标\stm32_paw3395_mouse\软件\PAW3395DM-T6QU.pdf`（英文 55 页）与同目录中文版
- **写任何 PAW3395 寄存器前必查手册原文**，禁止凭印象写地址/时序。

## 工程结构

```
APP/
  Sensor/     pixart_port.c（PixArt 家族 SPI 传输层）/ paw3395.c（芯片层）/ sensor.c（位移采集门面）
  key/        key_scan.c（按键扫描：移位去抖+稳态掩码+按下沿事件）
  profile/    profile.c（鼠标参数应用：DEFAULT_DPI 档位表、profile_dpi_task 物理键切档）
  usb_interface/ usb_data_send.c（mouse_report_task：打包 6 字节 HID 报文发送）
  user_config.h  调试开关 / USB 描述符宏 / 鼠标参数宏（DEFAULT_DPI）
Middlewares/  scheduler（毫秒时间片轮询）/ delay（DWT 微秒延时）/ SEGGER_RTT / easylogger
USB_DEVICE/   CubeMX 生成的 USB HID 定制（usbd_desc.c / usbd_hid.h / usbd_hid.c）
Core/         CubeMX 生成（main.c 的 USER CODE 区放应用初始化与任务注册）
MDK-ARM/      Keil 工程（AC5，J-Link）
```

## 当前进度（2026-12-01）

- 阶段1 ✅ PAW3395 驱动全链路（SPI 时序/七步上电/144 步初始化/ID 双校验），烧录通过
- 阶段2a ✅ 位移采集→USB 上报，光标跟手验收通过
- 阶段2b ✅ DPI 配置（sensor_dpi_config，先钳 DPI 域再编码，DEFAULT_DPI=1200，提交 750090c）
- 阶段3 ✅ 按键扫描 + HID 上报（提交 0522a70，烧录验收通过）：key_scan 模块（移位去抖/稳态掩码/按下沿事件）+ usb_data_send.c 的 `key_to_hid_report()` 位映射（KEY_1=DPI 键不进报文，KEY_2/3/4=左/中/右键）
- 阶段3 遗留收尾 ✅ **DPI 键切档已接线**（2026-12-01 提交 e4a56d0，烧录验收通过）：profile_dpi_task 10ms 轮询 `key_event_pop() & KEY_1` → 档位表 {400,800,1200,1600}（static const）循环 → sensor_dpi_config

## 后续开发大纲（用户拍板的顺序）

1. **阶段4 滚轮**：TIM2 编码器模式（PA0/PA1 TI12），5ms 任务读 `(int16_t)CNT` 判向累积，**发送成功才清零**（修参考工程 BUSY 丢格缺陷）。
2. **阶段5 整合清理**：调试开关收口（含 DPI_EVENT_DEBUG）、注释核对、sensor.c 门面分层整理等。
3. **真 1kHz 上报管线**（功能全部完善后）：always-armed 管线——任务侧发布快照（PRIMASK 短临界区），USB DataIn 中断重新武装；改动落点 usbd_hid.c（重生成会冲掉，须回查）；动手前先 BusHound 测基线；届时 BUSY 回滚机制退役。
4. **阶段6 USB 挂起/远程唤醒**：MOTION(PB1 EXTI) 作唤醒源，bmAttributes remote wakeup 位 + SetFeature 授权；挂起用 Sleep 模式；同时处理 usb_report_busy 挂起刷屏与 acc 累加器溢出钳位。
5. **阶段7 上位机驱动对接**（方向已定 2026-12-01，排期待拍板）：USB vendor 定义（feature report / vendor request）做成**薄传输层**——解析放 usb_interface，只调 profile 的 set/get，不直接摸 sensor；DPI 读回需补 profile_dpi_get；参数掉电保存需 flash 存储规划（F103C8 页擦除 1KB）。
6. **阶段8 鼠标宏**（方向已定 2026-12-01，排期待拍板）：APP/macro/ 独立模块——状态机（待机/播放）+ 步进时序 + 合成报文注入（播放期间压制真实按键）；宏配置存 profile/flash，事件来自 key 层。**前置依赖：key_event_pop 需改按位清**（现读后整体清零，profile 每 10ms pop 会把 KEY_2/3/4 按下沿顺带清掉；宏介入后多消费方互偷事件，届时重构消费接口）。

## 硬编码工作规约（每条都有踩坑史）

- **CubeMX 重新生成后必查**：usbd_desc.c / usbd_hid.h / usbd_hid.c 是否被冲掉（git diff 回查；bInterval 生效值在 usbd_hid.h 的 #ifndef 兜底）；uvprojx 会被整文件重排（XML 等价噪声，实质配置不变）；生成后核对 USB 48MHz 分频（`RCC_USBCLKSOURCE_PLL_DIV1_5`）与 usb_device.h 的 `extern hUsbDeviceFS`。
- **新模块接入 Keil 三件套**：源文件入 uvprojx 组 + IncludePath 加路径 + 编译收口（漏了就 cannot open header）。
- **日志规范**：每个 .c 用 log 宏前先 `#define LOG_TAG "xxx"` 再 `#include <elog.h>`；**日志字符串必须 ASCII**（AC5 解析不了字符串里的 UTF-8 中文，注释里可以）；不带时间戳。
- **文件尾必须有换行**（否则 #1-D 警告，反复踩坑）。
- **AC5 编译宽容清单**：`数组=标量`初始化只给警告（GCC 下是 error）、指针类型不匹配只给警告、标量下标误用要靠人工核对——交付前必须 0 警告 + 人工核对类型。
- 数组初始化器元素要写全（`{0xFF,0xFF,0xFF,0xFF}`，不能 `{0xFF}`——其余元素补 0）。
- 用户拍板保留的历史风格问题（sensor_dpi_config 的函数位置/注释/命名等）**按现状保留，review 时不再重复提**。

## 硬件关键信息

- 按键 KEY_1~4 = PB12~15，**按下接地低有效**，MCU 内部上拉（按下=0，掩码=1 需取反映射）。实际功能分配（用户拍板，2026-12-01）：KEY_1=DPI 切档键（不进 HID 报文），KEY_2=左键，KEY_3=中键，KEY_4=右键。
- PAW3395：VDD ≤2.1V（绝对最大，采购严禁 3.3V 规格）；SPI1 模式 3、9MHz、软件片选 PA4；NRESET=PB0（RC≈100ms）；MOTION=PB1（EXTI 下降沿，阶段6 才启用作唤醒源）。
- USB：全速，D+ 1.5k 上拉（板上 R23），枚举问题先换线换口再怀疑板子（历史教训）。
- 调试器 J-Link（JL2CM3）；日志走 RTT。
- 外壳：毒蝰 STL（stm32_paw3395_mouse/3D外壳/毒蝰），透镜 LM19-LSI 必装。

## 参考工程教训（手写时已规避/待规避）

- Delay.c 关停 SysTick 与 HAL_Delay 冲突 → 本工程用 DWT delay。
- 按键 if-else 互斥链检不出多键同按 → 本工程位掩码 + 移位去抖。
- 滚轮发送后即清零 → BUSY 时丢格 → 本工程"发送成功才清零"。
- 传感器初始化不校验 ID → 本工程 ID 双校验（0x00=0x51 且 0x5F=0xAE）。
- DPI_Config 是死代码从未调用（实际跑芯片默认 5000 CPI）；144 步表尾 `0x47=0x01` 提交的即默认值。
- 表尾 `0x5B=0x40`（只反转 Y）已适配装配方向，方向校正寄存器（AXIS_CONTROL）不必再动。
