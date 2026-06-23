---
title: BMS-Modbus RTU通信模块设计
tags:
  - project
  - embedded
  - bms
  - modbus
  - rs485
  - freertos
  - architecture
created: 2026-06-23
type: project
summary: 面向 STM32F103C8T6 + MAX13487 的 BMS 项目 Modbus RTU 通信模块设计，覆盖分层边界、UART DMA 接收链路、消息队列、解析状态机、寄存器映射、功能码实现和业务交换。
source:
  - projects/embedded/BMS电池管理系统/BMS-需求规格说明.md
  - projects/embedded/BMS电池管理系统/BMS-CubeMX与FreeRTOS软件架构设计.md
  - projects/embedded/BMS电池管理系统/BMS-芯片资料与接口约束.md
  - notes/嵌入式-UART-DMA空闲中断接收链路.md
  - notes/嵌入式-FreeRTOS任务通信与实时性.md
  - notes/嵌入式-模块边界问题清单.md
confidence: high
last_verified: 2026-06-23
---

# BMS-Modbus RTU通信模块设计

## 设计结论

本项目中的 Modbus RTU 模块应定位为 `RS485` 通信入口下的一套从站协议栈，用于上位机、网关或其他控制节点读取 BMS 状态、写入受控命令和维护参数。它不是新的业务层，也不应绕开 BMS 原有的 `Service -> Domain -> Driver` 安全链路。

结合本项目的分层设计，建议采用：

```text
App/ModbusTask
-> Service/modbus_rtu_service
-> Service/bms_comm_service
-> Domain/bms_state_machine + bms_protection
-> Device/bq76920 + EEPROM
-> BSP/bsp_uart_rs485 + DMA + Queue
-> MAX13487 + RS485
```

核心原则：

- `UART/DMA/IDLE` 负责搬运字节，不负责解析协议。
- 中断只做“取新增数据 + 投递消息”，不做 CRC、功能码和业务判断。
- ModbusTask 负责协议状态机、CRC16、功能码分发和异常响应。
- 业务读写不直接碰硬件寄存器，而是通过 `bms_sample_service`、`bms_control_service`、`bms_storage_service` 访问。
- 所有写命令都必须经过 `Domain` 层保护检查，不允许直接写 `CHG/DSG` 或 BQ769 配置寄存器。

## 项目背景与边界

本项目的硬件已具备 `RS485` 链路：

```text
STM32 PA2 -> 485_TX -> MAX13487 DI
STM32 PA3 -> 485_RX -> MAX13487 RO
MAX13487 485A/485B -> CN16
```

`MAX13487` 支持自动方向控制，这意味着软件层无需手动控制 `DE/RE` GPIO，但仍需处理以下协议约束：

- Modbus RTU 帧间隔 `t3.5`
- CRC16
- 从站地址
- 功能码合法性
- 寄存器地址/数量校验
- 多任务下 UART/DMA 缓冲和任务同步

范围内目标：

- 作为 BMS 从站响应上位机请求
- 支持状态读取、命令写入和参数维护
- 与 FreeRTOS 任务模型兼容
- 具备中断到任务的清晰边界
- 为后续扩展 Modbus 寄存器、设备参数和诊断信息预留接口

非目标：

- 当前阶段不实现 Modbus 主站
- 不实现一整套动态脚本寄存器
- 不允许通过 Modbus 直接修改 BQ769 底层硬件保护寄存器
- 不为协议方便而破坏 BMS 的本地保护优先级

## 与 BMS 分层架构的对齐

### 分层职责

| 层 | Modbus 相关职责 | 不负责什么 |
| --- | --- | --- |
| `Board` | 固化 `PA2/PA3`、USART 实例、终端电阻、波特率默认值 | 协议解析 |
| `BSP` | UART DMA、IDLE 中断、TX DMA、消息队列桥接、时间基准 | 功能码和寄存器语义 |
| `Device` | 如果需要，可提供 `rs485_port` 设备化封装 | BMS 业务规则 |
| `Service` | Modbus RTU 栈、寄存器映射、协议调度、业务适配 | 安全策略最终裁决 |
| `Domain` | 判断充放电命令是否允许、故障恢复、参数边界 | 串口收发细节 |
| `App Task` | ModbusTask 阻塞等待消息、调用协议栈、发送响应 | 直接操作 UART 寄存器 |

### 目录建议

```text
BMS_Project/
├─ BSP/
│  ├─ bsp_uart_rs485.c
│  ├─ bsp_uart_rs485.h
│  └─ bsp_time.c
├─ Service/
│  ├─ modbus_rtu/
│  │  ├─ modbus_rtu_core.c
│  │  ├─ modbus_rtu_core.h
│  │  ├─ modbus_rtu_crc16.c
│  │  ├─ modbus_rtu_regmap.c
│  │  ├─ modbus_rtu_dispatch.c
│  │  ├─ modbus_rtu_port.h
│  │  └─ modbus_rtu_types.h
│  ├─ bms_comm_service.c
│  ├─ bms_control_service.c
│  ├─ bms_sample_service.c
│  └─ bms_storage_service.c
├─ App/
│  └─ task_modbus.c
└─ Domain/
   ├─ bms_state_machine.c
   ├─ bms_protection.c
   └─ bms_fault.c
```

当前项目不建议额外创造独立 `Protocol/` 顶层目录。原因是本项目协议族暂时只有 `CAN + Modbus RTU` 两个入口，继续挂在 `Service/` 下更贴合现有 BMS 分层。如果后续出现 `Modbus TCP`、远程升级协议、私有诊断协议等多个协议族，再把 `modbus_rtu/` 提升为独立协议层更合理。

## 运行模型

### RTOS 对象

建议新增以下对象：

| 对象 | 类型 | 作用 |
| --- | --- | --- |
| `g_modbus_rx_queue` | Queue | ISR 向 ModbusTask 投递接收数据块 |
| `g_modbus_tx_done_notify` | Task Notification | TX DMA 完成通知 |
| `g_modbus_req_queue` | Queue | 业务控制请求到 ControlService |
| `g_modbus_resp_queue` | Queue | ControlService 返回执行结果 |
| `g_modbus_gap_timer` | Software Timer | 检测 `t3.5` 帧间隔 |

为什么这里使用 `Queue` 传中断接收数据：

- 用户明确要求从中断把接收数据通过消息队列交给 ModbusTask。
- Modbus RTU 在 BMS 场景下波特率通常是 `9600/19200/38400`，吞吐压力远低于高速日志流，队列复制成本可接受。
- 队列项可直接包含长度、时间戳和一段字节数据，任务侧更容易做状态机和错误统计。
- 如果后续波特率提高或协议流量增加，可把队列项改为“缓冲块描述符”，上层状态机不需要改动。

### 任务划分建议

| 任务 | 触发方式 | 职责 | 建议优先级 |
| --- | --- | --- | --- |
| `ModbusTask` | `xQueueReceive()` 阻塞等待 | 解析 RTU 帧、分发功能码、发送响应 | 中高 |
| `BatteryTask` | 周期 | 更新 `bms_snapshot_t` | 高 |
| `CanTask` | 事件/队列 | CAN 命令处理 | 中高 |
| `DisplayTask` | 周期 | 显示 | 低 |
| `DiagTask` | 周期 | 日志和统计 | 低 |

`ModbusTask` 不应高于 `BatteryTask` 的核心采样路径，但应高于显示和普通日志，以避免通信延迟过大。

## 核心数据结构设计

### Modbus 端口对象

```c
typedef struct {
    UART_HandleTypeDef *huart;
    DMA_HandleTypeDef  *hdma_rx;
    DMA_HandleTypeDef  *hdma_tx;
    QueueHandle_t       rx_queue;
    TaskHandle_t        owner_task;
    TimerHandle_t       gap_timer;
    uint8_t            *dma_buf;
    uint16_t            dma_buf_size;
    volatile uint16_t   last_pos;
} mb_port_t;
```

职责：

- 持有 UART/DMA 句柄
- 管理 DMA 环形接收缓冲
- 记录 `last_pos`
- 提供 ISR 到任务的消息通道
- 提供 TX DMA 发送能力

### 接收数据块

```c
typedef struct {
    uint16_t len;
    uint32_t tick;
    uint8_t  data[64];
} mb_rx_chunk_t;
```

说明：

- 中断每次只投递一个固定大小 chunk
- 若新增数据大于 `64` 字节，可拆成多条队列消息
- Modbus 标准单帧最大 ADU 不大，BMS 寄存器访问场景下 `64` 字节足够覆盖大多数块

### Modbus 协议对象

```c
typedef enum {
    MB_ROLE_SLAVE = 0,
} mb_role_t;

typedef enum {
    MB_RX_IDLE = 0,
    MB_RX_ACCUMULATE,
    MB_RX_WAIT_GAP,
    MB_RX_FRAME_READY,
    MB_RX_ERROR,
} mb_rx_state_t;

typedef struct {
    uint8_t       slave_addr;
    uint32_t      baudrate;
    mb_role_t     role;
    mb_rx_state_t rx_state;
    uint8_t       frame_buf[256];
    uint16_t      frame_len;
    uint16_t      frame_expected;
    uint32_t      last_rx_tick;
    uint16_t      crc_error_cnt;
    uint16_t      addr_error_cnt;
    uint16_t      func_error_cnt;
    uint16_t      overflow_cnt;
    mb_port_t    *port;
    void         *regmap;
    void         *user_ctx;
} mb_rtu_t;
```

说明：

- 当前只实现从站，因此 `role` 保留是为了未来扩展
- `frame_expected` 用于按功能码判断最小/固定帧长
- `user_ctx` 可指向 `bms_comm_service` 或系统上下文

### 寄存器映射项

```c
typedef enum {
    MB_REG_INPUT = 0,
    MB_REG_HOLDING,
} mb_reg_space_t;

typedef enum {
    MB_REG_RO = 0,
    MB_REG_RW,
} mb_reg_perm_t;

typedef int (*mb_reg_read_cb_t)(void *ctx, uint16_t addr, uint16_t qty, uint16_t *out);
typedef int (*mb_reg_write_cb_t)(void *ctx, uint16_t addr, uint16_t qty, const uint16_t *in);

typedef struct {
    mb_reg_space_t   space;
    uint16_t         start_addr;
    uint16_t         reg_count;
    mb_reg_perm_t    perm;
    mb_reg_read_cb_t read_cb;
    mb_reg_write_cb_t write_cb;
    void            *cb_ctx;
    const char      *name;
} mb_reg_entry_t;
```

设计意图：

- 用“寄存器块”而不是“单寄存器一个函数”减少表项数量
- 通过 `callback + ctx` 解耦协议层和业务层
- 为后续增加校准区、维护区、制造参数区预留空间

### BMS 业务交换对象

```c
typedef enum {
    BMS_CTRL_CHG_ENABLE = 0,
    BMS_CTRL_DSG_ENABLE,
    BMS_CTRL_CLEAR_FAULT,
    BMS_CTRL_SET_ADDR,
    BMS_CTRL_SET_BAUD,
} bms_ctrl_cmd_t;

typedef struct {
    bms_ctrl_cmd_t cmd;
    uint16_t       value;
    uint32_t       source;
    uint32_t       timeout_ms;
} bms_control_request_t;

typedef struct {
    uint8_t  accepted;
    uint16_t reason;
    uint16_t echo_value;
} bms_control_ack_t;
```

`source` 可标记来自 `CAN`、`Modbus` 或未来 `LoRa`，用于诊断和仲裁。

## 寄存器映射设计

### 设计原则

- 状态量优先放 `Input Register (0x04)`，只读
- 配置和受控命令放 `Holding Register (0x03/0x06/0x10)`，读写
- 保护参数不默认开放写入，必要时要求维护模式或解锁寄存器
- 与内部 `bms_snapshot_t` 和 `bms_control_request_t` 对齐，不让协议层直接碰 BQ769 寄存器

### 建议地址表

#### Input Register

| 地址 | 数量 | 含义 | 来源 |
| --- | --- | --- | --- |
| `0x0000` | 1 | 总电压 `mV` | `bms_snapshot_t.pack_mv` |
| `0x0001` | 2 | 电流 `mA`，高/低字 | `bms_snapshot_t.current_ma` |
| `0x0003` | 1 | 温度 `0.1C` | `bms_snapshot_t.temp_c` |
| `0x0004` | 1 | SOC `%` | `bms_snapshot_t.soc_percent` |
| `0x0005` | 2 | `fault_flags` 高/低字 | `bms_snapshot_t.fault_flags` |
| `0x0010` | 5 | `Cell1~Cell5 mV` | `bms_snapshot_t.cell_mv[]` |
| `0x0020` | 1 | 充电使能状态 | `chg_enabled` |
| `0x0021` | 1 | 放电使能状态 | `dsg_enabled` |
| `0x0022` | 1 | 数据有效标志 | `valid` |
| `0x0023` | 2 | 最近更新时间戳 | `timestamp_ms` |

#### Holding Register

| 地址 | 数量 | 含义 | 访问规则 |
| --- | --- | --- | --- |
| `0x0100` | 1 | 充电请求：`0/1` | 写入后进入 ControlService |
| `0x0101` | 1 | 放电请求：`0/1` | 写入后进入 ControlService |
| `0x0102` | 1 | 清故障请求：写 `0x55AA` | 需校验 |
| `0x0110` | 1 | Modbus 从站地址 | 写入后保存到 EEPROM |
| `0x0111` | 1 | 波特率枚举 | 写入后保存，重启生效或延迟生效 |
| `0x0112` | 1 | 通信超时 | 可选 |
| `0x0120` | 1 | 维护模式解锁字 | 默认锁定 |
| `0x0130` | 1 | 设计容量 `mAh/100` | 参数区 |

不建议第一版开放这些写入：

- BQ769 `OV_TRIP/UV_TRIP/PROTECTx`
- 校准增益偏移
- 直接 MOS 门控位

原因很直接：这类参数改变的是安全边界，不是普通业务参数。它们必须和权限模型、制造流程、实测验证绑定，不能因为上位机好用就对外暴露。

## UART/DMA 接收链路设计

### 设计目标

- 利用 DMA 降低逐字节中断成本
- 用 IDLE 中断及时感知一段数据到达
- 用队列把数据交给 ModbusTask
- 不在 ISR 中做 CRC、状态机和功能码处理

### 推荐链路

```mermaid
sequenceDiagram
    participant PC as 上位机
    participant UART as USART+DMA
    participant ISR as UART IDLE ISR
    participant Q as g_modbus_rx_queue
    participant Task as ModbusTask
    participant Core as modbus_rtu_core

    PC->>UART: Modbus RTU 字节流
    UART->>UART: DMA写入环形缓冲
    UART->>ISR: IDLE中断
    ISR->>ISR: 计算新增字节
    ISR->>Q: xQueueSendFromISR(chunk)
    Q->>Task: 唤醒并取出chunk
    Task->>Core: feed(chunk)
    Core->>Core: 状态机累计/CRC/功能码解析
```

### 为什么不用“ISR 直接解析”

因为这会同时踩中几个边界错误：

- ISR 变长，最坏时间不可控
- 协议错误路径和业务错误路径挤在中断上下文
- 一旦要访问快照、队列、EEPROM 或控制服务，ISR 会不可维护
- 调试时很难区分 DMA 收包问题、协议解析问题和业务拒绝问题

### BSP 接口建议

```c
int bsp_rs485_uart_start_rx_dma(mb_port_t *port);
int bsp_rs485_uart_stop_rx_dma(mb_port_t *port);
int bsp_rs485_uart_send_dma(mb_port_t *port, const uint8_t *buf, uint16_t len);
uint32_t bsp_rs485_get_tick_ms(void);
```

### ISR 伪代码

```c
void USARTx_IRQHandler(void)
{
    if (__HAL_UART_GET_FLAG(&huartx, UART_FLAG_IDLE)) {
        __HAL_UART_CLEAR_IDLEFLAG(&huartx);
        mb_port_idle_isr(&g_mb_port);
    }
}

void mb_port_idle_isr(mb_port_t *port)
{
    uint16_t pos = port->dma_buf_size - __HAL_DMA_GET_COUNTER(port->hdma_rx);
    uint16_t new_len = calc_delta(pos, port->last_pos, port->dma_buf_size);

    while (new_len > 0) {
        mb_rx_chunk_t item;
        uint16_t take = MIN(new_len, sizeof(item.data));

        item.len = copy_from_dma_ring(item.data, take, port->dma_buf, port->last_pos, port->dma_buf_size);
        item.tick = xTaskGetTickCountFromISR();

        xQueueSendFromISR(port->rx_queue, &item, NULL);
        port->last_pos = advance_pos(port->last_pos, take, port->dma_buf_size);
        new_len -= take;
    }
}
```

说明：

- 这里选择“ISR 拷贝到队列项”而不是“队列传 DMA 指针”，是为了避免任务处理不及时导致 DMA 环形缓冲被覆盖
- 这会带来一次额外拷贝，但在典型 BMS Modbus 负载下是可接受的

## RTU 解析状态机设计

### 为什么不能只靠 IDLE 判帧

知识库已有约束：`IDLE` 只表示串口线空闲了至少一个字符时间，它不是完整帧保证。因此 Modbus 解析仍然需要协议状态机和 `t3.5` 逻辑。

建议采用“数据块 + 静默间隔 + 期望长度”三者结合：

- 队列收到 chunk 后进入累计状态
- 每收到 chunk 就重启 `gap_timer`
- `gap_timer` 到期说明满足一次 `t3.5` 静默间隔，当前缓冲视为一帧候选
- 再由协议层校验地址、功能码、长度和 CRC16

### 状态定义

```text
MB_RX_IDLE
-> MB_RX_ACCUMULATE
-> MB_RX_WAIT_GAP
-> MB_RX_FRAME_READY
-> MB_RX_IDLE

异常分支:
MB_RX_ACCUMULATE -> MB_RX_ERROR -> MB_RX_IDLE
```

### 状态含义

| 状态 | 含义 |
| --- | --- |
| `MB_RX_IDLE` | 当前没有正在累计的候选帧 |
| `MB_RX_ACCUMULATE` | 正在接收并拼接 chunk |
| `MB_RX_WAIT_GAP` | 已有数据，等待 `t3.5` 确认帧边界 |
| `MB_RX_FRAME_READY` | 一帧候选数据已完成，可进入 CRC 和功能码解析 |
| `MB_RX_ERROR` | 长度溢出、功能码不支持或 CRC 错误，进入统计后重置 |

### 解析流程

```text
Queue Receive(chunk)
-> append_to_frame_buf()
-> restart_gap_timer()
-> if length overflow: error

gap_timer expired
-> mark FRAME_READY
-> check addr
-> check function code
-> check expected length
-> crc16 verify
-> dispatch
```

### 期望长度判断

对固定长度功能码，可在功能码层做基本长度检查：

- `0x03/0x04` 请求固定 8 字节
- `0x06` 请求固定 8 字节
- `0x10` 请求长度 = `9 + byte_count`

这样可以比单纯等 CRC 更早发现错包。

## CRC16 模块设计

### 标准

Modbus RTU CRC16：

- 初始值：`0xFFFF`
- 多项式：`0xA001`
- 低字节先发送

### 接口建议

```c
uint16_t modbus_crc16_calc(const uint8_t *buf, uint16_t len);
int modbus_crc16_check(const uint8_t *buf, uint16_t len);
```

### 设计要点

- CRC 模块独立，不放进 UART/BSP
- 提供 host 侧单元测试
- 用标准示例帧校验
- 错误计数纳入 `mb_rtu_t.crc_error_cnt`

## 功能码实现设计

### 第一阶段实现建议

| 功能码 | 名称 | 用途 |
| --- | --- | --- |
| `0x03` | Read Holding Registers | 读配置和控制相关寄存器 |
| `0x04` | Read Input Registers | 读电压、电流、温度、SOC、故障 |
| `0x06` | Write Single Register | 写单个控制寄存器 |
| `0x10` | Write Multiple Registers | 写多寄存器参数 |

不建议第一版实现：

- `0x01/0x02` 线圈/离散输入
- `0x05/0x0F` 写线圈

原因：

- 当前 BMS 状态主要是数值型，不是大量离散布尔量
- 线圈会让协议表变得碎片化
- `0x03/0x04/0x06/0x10` 已足够覆盖读取状态、写控制和写参数

### 分发接口

```c
int modbus_dispatch_request(mb_rtu_t *ctx,
                            const uint8_t *req,
                            uint16_t req_len,
                            uint8_t *resp,
                            uint16_t *resp_len);
```

### 异常响应

建议支持标准异常码：

| 异常码 | 含义 | 触发场景 |
| --- | --- | --- |
| `0x01` | Illegal Function | 未实现功能码 |
| `0x02` | Illegal Data Address | 地址不在映射表内 |
| `0x03` | Illegal Data Value | 数量、值范围或解锁条件非法 |
| `0x04` | Slave Device Failure | 内部错误、EEPROM 失败 |
| `0x06` | Slave Device Busy | 控制服务忙、等待执行结果超时 |

## 业务层数据交换设计

### 只读状态读取

`0x04` 读取状态时，Modbus 层不直接访问 BQ769，而是读取 `bms_snapshot_t`：

```text
ModbusTask
-> modbus_regmap_read_input()
-> bms_sample_service_get_snapshot()
-> snapshot打包为寄存器
-> 回包
```

这样做的收益：

- Modbus、CAN、OLED 看到的是同一份状态快照
- 避免多任务直接抢芯片
- 保留“原始寄存器值 -> 工程值 -> 协议打包值”的调试链路

### 写控制寄存器

对于 `0x0100/0x0101/0x0102` 这种控制类 Holding Register，流程应为：

```mermaid
flowchart LR
    Req[Modbus 写寄存器请求]
    Req --> Validate[地址/值合法性校验]
    Validate --> CtrlReq[生成 bms_control_request_t]
    CtrlReq --> CtrlSvc[bms_control_service]
    CtrlSvc --> Domain[Domain 安全检查]
    Domain --> Driver[必要时写 BQ769 或清故障]
    Driver --> Ack[返回 bms_control_ack_t]
    Ack --> Resp[生成 Modbus 正常响应或异常响应]
```

关键约束：

- ModbusTask 不直接写 `CHG/DSG`
- `clear fault` 也必须检查是否满足恢复条件
- `set address`、`set baud` 类参数写入需要同步到 `bms_storage_service`

### 参数写入

参数类 Holding Register 采用“两阶段提交”更稳妥：

```text
写寄存器
-> RAM中的待生效配置
-> 参数合法性检查
-> bms_storage_service_save()
-> EEPROM CRC校验
-> 响应成功
```

如果 EEPROM 保存失败，返回 `0x04 Slave Device Failure`。

## ModbusTask 设计

### 任务主循环

```c
void task_modbus(void *argument)
{
    mb_rx_chunk_t chunk;

    modbus_init(&g_modbus);
    bsp_rs485_uart_start_rx_dma(g_modbus.port);

    for (;;) {
        if (xQueueReceive(g_modbus.port->rx_queue, &chunk, portMAX_DELAY) == pdPASS) {
            modbus_feed_chunk(&g_modbus, &chunk);
            modbus_try_parse_frames(&g_modbus);
        }
    }
}
```

### 为什么适合 Queue

- `ModbusTask` 可完全阻塞等待，不轮询串口
- ISR 与任务边界清楚
- 后续可为不同串口或不同节点创建多个实例
- 调试时可以记录每次投递的 chunk 长度和队列水位

## 发送链路设计

### TX 方案

建议使用 UART TX DMA：

```text
ModbusTask 组帧
-> bsp_rs485_uart_send_dma()
-> UART TX DMA
-> TX complete ISR
-> Task Notification 给 ModbusTask
```

由于 `MAX13487` 自带自动方向控制，不需要额外 GPIO 翻转 `DE/RE`，但仍需处理：

- TX 忙状态
- 连续响应之间的最小间隔
- 发送超时

### 发送保护

- 同一时刻只允许一个响应在发送
- 若上一个响应未完成，不接受新的主动发送请求
- 如果后续要支持主站模式或主动上报，再增加发送队列，不要在第一版过度设计

## 可扩展性设计

### 1. 协议与业务解耦

寄存器映射通过 `callback + ctx` 绑定业务能力，而不是协议层直接读写全局变量。后续扩展时：

- 新增寄存器块只加表项和回调
- 新增参数区不需要改 CRC/串口层
- 如果后续切到 `Modbus TCP`，可复用寄存器映射和功能码分发层

### 2. 队列项可从“数据块”升级为“块描述符”

当前为了简单与稳妥，ISR 复制数据到队列项。若以后波特率提高，可改为：

```text
ISR -> buffer pool block -> queue descriptor -> task free block
```

这样上层 `modbus_feed_chunk()` 和状态机保持不变。

### 3. 寄存器权限模型

建议预留维护模式和制造模式：

- 普通模式：只读状态 + 基本控制
- 维护模式：允许写通信地址、波特率、容量
- 制造模式：才允许接触受保护参数

### 4. 多协议入口复用同一控制服务

Modbus、CAN、未来 LoRa 都应共享：

- `bms_control_request_t`
- `bms_control_ack_t`
- `Domain` 安全检查

而不是每种协议各写一套“允许打开充电”的判断。

## 失败路径与诊断设计

建议统计以下计数器：

```c
typedef struct {
    uint32_t rx_chunk_cnt;
    uint32_t rx_overflow_cnt;
    uint32_t queue_full_cnt;
    uint32_t crc_err_cnt;
    uint32_t addr_err_cnt;
    uint32_t func_err_cnt;
    uint32_t illegal_addr_cnt;
    uint32_t illegal_value_cnt;
    uint32_t busy_resp_cnt;
    uint32_t tx_timeout_cnt;
} mb_diag_counters_t;
```

这些计数器应能通过：

- 调试串口日志
- Modbus 诊断寄存器
- DiagTask 周期打印

被观察到。

常见失败路径：

- UART DMA 缓冲溢出
- 队列满
- `t3.5` 定时器误用
- CRC16 错误
- 地址越界
- 维护寄存器未解锁
- ControlService 忙或超时
- EEPROM 写失败

## 验证计划

### Host 侧

- CRC16 单元测试
- 功能码长度校验测试
- 地址越界/数量越界测试
- 异常响应测试
- 半包、粘包、错包和跨 chunk 帧测试

### 板级联调

- 上位机连续读 `0x04` 状态寄存器
- 写 `0x0100/0x0101` 观察控制请求是否进入 Domain
- 故障状态下注入开启命令，确认被拒绝
- 改地址、改波特率并验证 EEPROM 生效
- 高低波特率下压测队列水位和 `queue_full_cnt`

### 仪器验证

- 逻辑分析仪抓 `RS485 A/B`
- 确认帧间隔和响应时延
- 验证异常响应 CRC 和字节序

## 面试表达

可以这样说：

> 在这个 BMS 项目里，我把 Modbus RTU 设计成 RS485 通信入口下的一套从站协议栈。底层用 UART DMA + IDLE 中断接收字节流，中断里只计算 DMA 新增数据并通过 FreeRTOS 消息队列把数据块投递给 ModbusTask。任务侧用状态机处理半包、粘包、帧间隔和 CRC16，再按功能码访问寄存器映射表。协议层不直接操作 BQ769，也不直接开关 CHG/DSG，而是通过 bms_comm_service 和 bms_control_service 生成统一的控制请求，交给 Domain 做故障和保护检查，允许后再执行。这样把 UART/DMA、中断、协议、业务和安全边界拆开了，后续扩展寄存器、切到 Modbus TCP 或增加 LoRa 协议都不需要重写核心业务规则。

不要这样说：

```text
串口收到帧后在中断里解析 CRC，功能码直接写寄存器，收到开关命令就控制 MOS。
```

这个说法的问题是把中断、协议和业务全混在一起，违反了当前 BMS 项目的分层约束，也会让安全边界失效。

## 相关链接

- [[BMS-需求规格说明]]
- [[BMS-CubeMX与FreeRTOS软件架构设计]]
- [[BMS-芯片资料与接口约束]]
- [[BMS-实板网表硬件资源整理]]
- [[BMS-项目串讲与面试表达]]
- [[../../嵌入式面试/BMS电池管理系统项目面试追问题库|BMS 电池管理系统项目面试追问题库]]
- [[../../../notes/嵌入式-UART-DMA空闲中断接收链路|UART DMA 空闲中断接收链路]]
- [[../../../notes/嵌入式-FreeRTOS任务通信与实时性|FreeRTOS 任务通信与实时性]]
- [[../../../notes/嵌入式-模块边界问题清单|模块边界问题清单]]
