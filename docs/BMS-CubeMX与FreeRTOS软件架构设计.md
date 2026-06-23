---
title: BMS-CubeMX与FreeRTOS软件架构设计
tags:
  - project
  - embedded
  - bms
  - stm32
  - freertos
  - architecture
created: 2026-06-23
type: project
summary: 基于 STM32F103C8T6、BQ7692003PWR、CubeMX HAL 和 FreeRTOS 的 BMS 软件分层架构设计，明确生成代码、平台层、驱动层、服务层、领域层和任务入口的边界。
source:
  - projects/embedded/BMS电池管理系统/BMS-需求规格说明.md
  - projects/embedded/BMS电池管理系统/BMS-教材实现链路整理.md
  - projects/embedded/BMS电池管理系统/BMS-项目串讲与面试表达.md
confidence: high
last_verified: 2026-06-23
---

# BMS-CubeMX与FreeRTOS软件架构设计

## 设计结论

本项目在引入 CubeMX 生成代码和 FreeRTOS 后，软件架构不应改成“应用层、驱动层、RTOS 层”这种松散结构，而应保持 BMS 安全链路清晰：

```text
Hardware
-> CubeMX HAL / CMSIS / FreeRTOS
-> Board / BSP / Port
-> Device Driver
-> Service
-> Domain
-> App Tasks
```

原有 `Board -> BSP -> Driver -> Service -> Domain -> App` 仍然成立，但需要补充两条规则：

- CubeMX 生成代码属于平台基础设施，不承载 BMS 业务逻辑。
- FreeRTOS 属于调度机制，任务函数只做触发、等待、消息分发和错误上报，不直接承载保护策略。

核心原则：

> 生成层负责初始化和 HAL 句柄，BSP 负责资源互斥和端口适配，Driver 负责器件语义，Service 负责组织流程，Domain 负责 BMS 安全规则，App Task 只负责调度入口。

## 架构图

```mermaid
flowchart TD
    HW[Hardware: 5S 电池组 / BQ769 / MOS / NTC / OLED / CAN / EEPROM / LoRa]
    Cube[CubeMX Generated: main / gpio / i2c / can / spi / usart / freertos]
    RTOS[FreeRTOS: task / mutex / queue / event / timer]
    Board[Board: 网表事实 / 引脚 / 电源 / 安全默认态]
    BSP[BSP-Port: I2C / CAN / SPI / UART / GPIO / Tick / Log]
    Driver[Device Driver: BQ769 / OLED / M24C02 / TJA1050-CAN / LLCC68]
    Service[Service: 采样 / 控制 / 通信 / 显示 / 参数保存]
    Domain[Domain: 状态机 / 保护策略 / SOC / 故障管理]
    App[App Tasks: BatteryTask / CanTask / DisplayTask / DiagTask]

    HW --> Cube
    Cube --> RTOS
    Cube --> Board
    RTOS --> BSP
    Board --> BSP
    BSP --> Driver
    Driver --> Service
    Service --> Domain
    Domain --> App
    App --> Service
```

这个图不是调用方向的唯一表达。实际代码中 App Task 会调用 Service，Service 调用 Driver，Driver 调用 BSP；Domain 由 Service 输入数据并给出策略结果。图中重点是表达责任边界。

## 目录建议

```text
BMS_Project/
├─ Core/                         # CubeMX 生成，尽量只在 USER CODE 区调用项目入口
│  ├─ Inc/
│  └─ Src/
│     ├─ main.c
│     ├─ freertos.c
│     ├─ gpio.c
│     ├─ i2c.c
│     ├─ can.c
│     ├─ spi.c
│     ├─ usart.c
│     └─ stm32f1xx_it.c
├─ Drivers/                      # STM32 HAL / CMSIS，由 CubeMX 管理
├─ Middlewares/                  # FreeRTOS，由 CubeMX 管理
├─ Board/
│  ├─ board_pins.h               # TEL 网表固化出的引脚和外设实例
│  ├─ board_config.h             # 电池串数、检流电阻、默认阈值来源
│  └─ board_init.c               # 板级安全默认态检查
├─ BSP/
│  ├─ bsp_i2c.c                  # I2C mutex、超时、bus recovery
│  ├─ bsp_can.c                  # CAN 收发、过滤器、错误状态
│  ├─ bsp_spi.c
│  ├─ bsp_gpio.c
│  ├─ bsp_time.c
│  └─ bsp_log.c
├─ Device/
│  ├─ bq76920.c                  # BQ7692003PWR CRC 读写、寄存器、采样原始值
│  ├─ oled_ssd1306.c
│  ├─ eeprom_m24c02.c
│  └─ lora_llcc68.c
├─ Service/
│  ├─ bms_sample_service.c       # 采样编排和状态快照更新
│  ├─ bms_control_service.c      # 充放电控制请求、执行和读回
│  ├─ bms_comm_service.c         # CAN/RS485/LoRa 协议入口
│  ├─ bms_display_service.c      # 显示数据组织
│  └─ bms_storage_service.c      # 参数保存与 CRC
├─ Domain/
│  ├─ bms_model.h                # BMS 状态快照和控制请求模型
│  ├─ bms_state_machine.c        # Idle / Charge / Discharge / Fault / Sleep
│  ├─ bms_protection.c           # OV / UV / OCD / SCD / 温度策略
│  ├─ bms_soc.c                  # OCV + 温度补偿，后续扩展库仑积分
│  └─ bms_fault.c                # 故障码、锁存、恢复条件
├─ App/
│  ├─ app_main.c                 # 项目初始化入口
│  ├─ task_battery.c             # 周期采样任务
│  ├─ task_can.c                 # CAN 命令任务
│  ├─ task_modbus.c              # Modbus RTU 协议任务
│  ├─ task_display.c             # OLED 刷新任务
│  └─ task_diag.c                # 日志和诊断任务
└─ Common/
   ├─ bms_error.h
   ├─ crc8.c
   ├─ fixed_point.c
   └─ ring_buffer.c
```

## CubeMX 生成代码边界

### CubeMX regenerate 必须人工合并的点（GNU Arm 工具链版）

当前工程主链为 `cmake + gnu-arm`，FreeRTOS 通过手工源码 drop 接入，不走 CubeMX
Middleware 选项。每次 CubeMX 重新生成 `Core/` 后，需要重新合并以下三处：

1. `Core/Src/main.c` 中 `USER CODE BEGIN Includes` 加入 `#include "app_main.h"`。
2. `Core/Src/main.c` 中 `USER CODE BEGIN 2` 加入 `app_main();`。
3. `Core/Src/stm32f1xx_it.c`：
   - **删除** `SVC_Handler` 与 `PendSV_Handler` 两个空实现（由 FreeRTOS 端口
     通过 `FreeRTOSConfig.h` 的 `#define xPortPendSVHandler PendSV_Handler` /
     `#define vPortSVCHandler SVC_Handler` 直接接管）。
   - `SysTick_Handler` 中 `USER CODE BEGIN SysTick_IRQn 1` 区追加：

     ```c
     #include "FreeRTOS.h"
     #include "task.h"
     if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
         xPortSysTickHandler();
     }
     ```

`cmake/stm32cubemx/CMakeLists.txt` 由 CubeMX 重写，FreeRTOS 与自研层的装配分别位于
`cmake/freertos/CMakeLists.txt` 与 `cmake/user/CMakeLists.txt`，不会被覆盖。

CubeMX 生成的 `Core/`、`Drivers/`、`Middlewares/` 应视为平台代码，不作为业务代码主要承载区。

推荐保留在 CubeMX 层的内容：

- 时钟树、GPIO、I2C、CAN、SPI、UART、NVIC、FreeRTOS 对象生成。
- HAL 句柄定义，例如 `hi2c1`、`hcan`、`hspi1`。
- 中断入口和 HAL callback 的最小转发。
- `MX_FREERTOS_Init()` 中创建任务、队列、互斥锁和事件组。

不建议放在 CubeMX 层的内容：

- BQ769 采样公式。
- OV/UV/OCD/SCD 保护判断。
- SOC 估算。
- CAN 命令安全校验。
- OLED 显示页面拼接。
- CHG/DSG 直接控制策略。

`main.c` 中推荐只做平台初始化和项目入口调用：

```c
int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_CAN_Init();
    MX_SPI1_Init();
    MX_USART1_UART_Init();

    app_platform_preinit();

    osKernelInitialize();
    MX_FREERTOS_Init();
    osKernelStart();

    while (1) {
    }
}
```

## FreeRTOS 任务模型

推荐第一阶段只保留四类核心任务。进入扩展通信阶段后，再加入 `ModbusTask`，避免一开始把 RS485、LoRa、参数保存全部铺开。

| 任务 | 建议周期/触发 | 职责 | 禁止事项 |
| --- | --- | --- | --- |
| `BatteryTask` | 100 ms 到 500 ms 周期 | 调用采样服务，更新快照，触发 Domain 更新 | 直接刷新 OLED 或解析 CAN |
| `CanTask` | 队列/中断通知触发 | 接收 CAN 帧，校验后提交控制请求，发送回执 | 直接写 BQ769 `CHG/DSG` |
| `ModbusTask` | 队列阻塞等待 | 解析 RTU 帧、CRC16、寄存器映射和异常响应 | 在 ISR 中做协议解析或直接写 FET |
| `DisplayTask` | 500 ms 到 1000 ms 周期 | 读取快照，刷新 OLED | 直接访问 BQ769 寄存器 |
| `DiagTask` | 1000 ms 周期或事件触发 | 输出错误计数、任务水位、总线状态 | 修改保护策略 |

任务之间通过快照、队列和事件同步：

```mermaid
flowchart LR
    BatteryTask --> SampleService
    SampleService --> Snapshot[(BMS Snapshot)]
    Snapshot --> DisplayTask
    Snapshot --> CanReport[CAN 状态回传]

    CanTask --> CmdQueue[(Control Request Queue)]
    CmdQueue --> ControlService
    ControlService --> DomainCheck[Domain 安全检查]
    DomainCheck --> BQDriver[BQ769 Driver]
    BQDriver --> Ack[执行读回和回执]
```

## 共享资源设计

### I2C 总线

本项目中 BQ769、OLED、M24C02 共用 I2C。FreeRTOS 下必须统一经过 `bsp_i2c_transfer()`，由 BSP 层处理：

- mutex 互斥。
- 超时。
- CRC 错误计数。
- NACK 计数。
- bus recovery。
- 任务上下文与中断上下文边界。

禁止多个任务直接调用 `HAL_I2C_Mem_Read()` 或 `HAL_I2C_Master_Transmit()`。

### CAN 控制链路

CAN 命令入口必须走安全链路：

```text
CAN RX
-> ID / DLC / 数据范围校验
-> 控制请求入队
-> Control Service
-> Domain 检查 BQ769 故障、单体电压、温度、电流、当前状态
-> Driver 写 CHG/DSG
-> 读回 SYS_CTRL2 / SYS_STAT
-> CAN 回传执行结果
```

控制层不允许因为收到 `0x01` 或 `0x02` 就直接打开充放电路径。故障状态下远程命令必须被拒绝并返回原因。

### 状态快照

显示、通信、诊断不应各自读取芯片。建议由采样服务统一维护快照：

```c
typedef struct {
    uint16_t cell_mv[5];
    uint16_t pack_mv;
    int32_t current_ma;
    int16_t temp_c;
    uint8_t soc_percent;
    uint32_t fault_flags;
    uint8_t chg_enabled;
    uint8_t dsg_enabled;
    uint32_t timestamp_ms;
    uint8_t valid;
} bms_snapshot_t;
```

快照需要配合 mutex 或双缓冲，保证 `BatteryTask` 更新时 `DisplayTask` 和 `CanTask` 不读到半更新数据。

## 分层得失

### 收益

- CubeMX 可继续管理 HAL 初始化，减少底层配置成本。
- FreeRTOS 只承担调度职责，不污染 BMS 保护策略。
- BQ769、OLED、EEPROM 共 I2C 的冲突能集中处理。
- CAN 远程控制不会绕过本地保护状态。
- 项目面试时可以清楚说明“生成代码、平台适配、驱动、服务、领域规则、任务入口”的边界。

### 代价

- 文件数量增加，早期编码速度比直接写 `freertos.c` 慢。
- 需要先定义 `bms_snapshot_t`、`bms_control_request_t`、错误码和 BSP 接口。
- 如果团队纪律不足，Service 层容易变成杂物层。
- Domain 和 Service 的边界需要持续维护：Service 组织流程，Domain 判断规则。

### 不采用这种调整的风险

- BQ769、OLED、EEPROM 多任务抢 I2C，出现偶发 NACK、卡死或显示刷新影响采样。
- CAN 收到命令后直接写 FET，绕过 UV/OV/OCD/SCD 和温度异常检查。
- 采样值、显示值、CAN 上报值不一致，调试时无法判断哪个数据可信。
- CubeMX 重新生成后，业务代码混在 `main.c`、`freertos.c` 中被覆盖或难以迁移。

## 分阶段落地

### 阶段 1：平台与最小采样闭环

- CubeMX 只生成 GPIO、I2C、CAN、UART、FreeRTOS 基础对象。
- 建立 `Board/board_pins.h`。
- 建立 `BSP/bsp_i2c.c`，支持 mutex、超时和错误码。
- 建立 `Device/bq76920.c`，完成 CRC 读写、`SYS_STAT`、gain/offset 读取。
- `BatteryTask` 周期打印 BQ769 原始寄存器和工程值。

### 阶段 2：状态快照和显示

- 建立 `bms_snapshot_t`。
- `bms_sample_service` 更新快照。
- `DisplayTask` 只读快照刷新 OLED。
- 加入采样有效标志、时间戳和错误计数。

### 阶段 3：保护与 CAN 控制

- 建立 `bms_protection.c` 和 `bms_state_machine.c`。
- CAN `0x01/0x02` 只生成控制请求，不直接写 BQ769。
- `bms_control_service` 执行 Domain 检查、写 BQ769、读回状态、生成回执。

### 阶段 4：参数和扩展通信

- 加入 M24C02 参数保存，格式采用 `magic + version + length + payload + crc`。
- RS485/Modbus 和 LoRa 作为独立通信入口复用 Service，不另写一套保护逻辑。
- 增加 PC 侧公式测试、通信帧回归和故障注入记录。

其中 Modbus RTU 的具体方案见 [[BMS-Modbus RTU通信模块设计]]。

## 面试表达

可以这样表达：

> 这个 BMS 项目使用 CubeMX 生成 STM32F103 的 HAL、FreeRTOS 和外设初始化，但业务代码不放在生成层。软件上我把系统拆成 Board、BSP、Driver、Service、Domain 和 App Task：Board 固化网表事实，BSP 处理 I2C/CAN/SPI/GPIO 和 RTOS 互斥，Driver 封装 BQ769、OLED、EEPROM 等器件，Service 组织采样和控制流程，Domain 做保护策略、状态机和 SOC，App Task 只负责周期调度和消息入口。这样可以避免 OLED、EEPROM、BQ769 抢 I2C，也能保证 CAN 控制充放电前必须经过本地故障和保护状态检查。

不要这样表达：

```text
FreeRTOS 是中间层，应用层直接调用驱动层，CAN 收到命令后控制 BQ769。
```

这个说法的问题是没有说明共享总线、保护策略和远程命令安全边界。

## 相关链接

- [[BMS-需求规格说明]]
- [[BMS-教材实现链路整理]]
- [[BMS-项目串讲与面试表达]]
- [[BMS-CAN通信串讲与项目应用]]
- [[BMS-芯片资料与接口约束]]
- [[BMS-Modbus RTU通信模块设计]]
- [[../../嵌入式面试/BMS电池管理系统项目面试追问题库|BMS 电池管理系统项目面试追问题库]]
