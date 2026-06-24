---
title: BMS-M2-M6-开发执行计划
tags:
  - project
  - embedded
  - bms
  - plan
  - execution
created: 2026-06-24
type: project
summary: M1 完成后，按 M2-M6 顺序落地的开发执行计划。每个里程碑给出目标、范围边界、文件改动清单、关键设计、代码骨架、联调脚本、验收钩子与风险对策，便于按文件审核与按里程碑切版本。
source:
  - docs/BMS-需求规格说明.md
  - docs/BMS-开发计划与阶段执行清单.md
  - docs/BMS-里程碑验收表与联调测试清单.md
  - docs/BMS-CubeMX与FreeRTOS软件架构设计.md
  - docs/BMS-Modbus RTU通信模块设计.md
  - docs/BMS-芯片资料与接口约束.md
last_verified: 2026-06-24
---

# BMS-M2-M6-开发执行计划

## 0. 状态盘点（执行起点）

### 0.1 当前代码完成度

| 模块 | 状态 | 说明 |
| --- | --- | --- |
| `BSP/bsp_i2c` | 完成 | HAL_I2C + RTOS 互斥 + probe |
| `Common/crc8` | 完成 | BQ76920 PEC 多项式 0x07，初值 0x00 |
| `Device/BQ769/bq76920_regs` | 完成 | PEC 单/多字节读写 + 错误统计 |
| `Device/BQ769/bq76920` | 完成 | init / ADCGAIN-ADCOFFSET / sample / NTC 查表 / CC_READY 清除 / FET 控制接口 |
| `Service/bms_sample_service` | 完成 | 真数据快照 + protection/fault/state_machine 链路接入 |
| `Domain/bms_protection` | 部分 | 仅 OV/UV/OT/UT 阈值比较，未覆盖 OCD/SCD 与迟滞 |
| `Domain/bms_fault` | 部分 | 只锁存，无恢复条件、无清除计数、无最小持续时间 |
| `Service/bms_control_service` | 部分 | 故障下拒绝使能；**未实现读回确认、未实现清故障恢复策略** |
| `Device/OLED + display_service` | 完成 | OLED 真数据 + UART 回退 |
| `Service/bms_storage_service` | 占位 | M24C02 未落地 |
| `App/task_can` | 占位 | 等待 M4 |
| `App/task_modbus` | 占位 | 等待 M5 |
| `Device/LoRa` | 未启动 | 等待 M6 |

### 0.2 M1 → M2 必须先解决的前置补丁（硬伤清单）

> 这些补丁要在 M2 编码前完成，否则 M2 的"保护与控制"会建立在不准确的工程换算上。

- **P-M1.1 阈值工程换算**：当前 `board_config.h` 的 `BOARD_OCD_MA_DEFAULT / BOARD_SCD_MA_DEFAULT` 是 mA 抽象值，**未映射到 BQ76920 `PROTECT1/PROTECT2` 的位段编码与 Rsense 实际值**。需要建立 `Service/bms_protection_params.[ch]`（或扩展 `Domain/bms_protection_config.[ch]`），用结构体描述「工程量 → 寄存器编码」的双向映射。
- **P-M1.2 SHUNT 实测复核**：`BOARD_SHUNT_RESISTOR_MICRO_OHM = 2000U` 与需求文档"实板 Rsense = 5mΩ"不一致。必须以**实板万用表四线测量**为准锁定数值，否则电流读数有 2.5 倍系数偏差。
- **P-M1.3 静态零点漂移基线**：M1 联调时记录 60 秒静态电流漂移区间，落到 `board_config.h` 的 `BOARD_CC_ZERO_DEADBAND_MA`，用于上层"接近 0A"判定。
- **P-M1.4 CHG/DSG 极性实测**：用万用表测 MOS 栅极电平，把"软件 ON → 硬件导通"实测确认成 1 份附表，归档到 `docs/BMS-M1-联调实测记录.md`（新建）。

---

## 1. 总体路线图

```text
[已完成] M0 平台 bring-up
[已完成] M1 BQ76920 驱动与采样
       │
       ▼
M2 保护与充放电控制闭环   (本轮主线，2-3 周)
       │
       ▼
M3 显示·诊断·EEPROM 参数  (1 周)
       │
       ▼
M4 CAN 控制与状态回传     (1 周)
       │
       ▼
M5 RS485 / Modbus RTU     (1-2 周)
       │
       ▼
M6 LoRa 遥测              (按需，1 周以上)
```

### 1.1 总排期

| 周次 | 里程碑 | 主要交付 |
| --- | --- | --- |
| W1 | M1 → M2 过渡 | 4 项 P-M1 硬伤补丁完成 |
| W2 | M2a | 保护参数表 + 故障锁存与恢复 + OCD/SCD 配置 |
| W3 | M2b | CHG/DSG 控制 + 读回确认 + 状态机联调 |
| W4 | M3 | OLED 互斥 + 诊断增强 + EEPROM 参数 |
| W5 | M4 | CAN 收发 + 命令闭环 + 状态周期帧 |
| W6-W7 | M5 | RS485 DMA + Modbus RTU 从站 + 寄存器映射 |
| W8+ | M6 | LoRa 遥测 |

---

## 2. M2：保护与充放电控制闭环

### 2.1 目标

把"软件能改 SYS_CTRL2 位"提升到"软件 → 硬件 → 输出端"的**完整安全控制链**：

```text
控制命令
  -> Domain 安全检查 (故障态/阈值/状态机)
  -> bq76920_set_chg / set_dsg
  -> 读回 SYS_CTRL2 确认
  -> 实测 MOS 栅极 & 输出端电压一致
  -> 故障锁存与恢复路径明确
```

### 2.2 范围边界

| 在 M2 做 | 不在 M2 做 |
| --- | --- |
| OV/UV 迟滞与最小持续时间 | OCD/SCD 软件二次确认（硬件已担保） |
| OCD/SCD 阈值寄存器编码与下发 | NTC 多通道（TS2/TS3） |
| 故障恢复条件 + 自动/手动清除 | 远程 CAN/Modbus 命令（M4/M5） |
| CHG/DSG 控制读回 + 不一致回退 | 主动均衡 |
| 状态机 INIT/IDLE/CHARGE/DISCHARGE/FAULT 全迁移 | SHIP/SLEEP（M3 末或单独 spike） |
| 阈值参数表（工程值 ↔ 寄存器） | EEPROM 持久化（M3） |

### 2.3 拆分两轮：M2a + M2b

#### 2.3.1 M2a：保护参数表 + 故障锁存与恢复

**文件改动**

```text
Board/board_config.h                     # 阈值工程值统一定义
Domain/bms_protection_config.h           # 新增：阈值结构体 + 寄存器编码映射
Domain/bms_protection_config.c           # 新增：默认表 + 工程值 -> PROTECT1/2/3 编码
Domain/bms_protection.h                  # 增 hysteresis 与持续时间接口
Domain/bms_protection.c                  # 重写：带迟滞 + 持续计数
Domain/bms_fault.h                       # 增 last_clear_ms、persist_ms、recovery 接口
Domain/bms_fault.c                       # 新增 bms_fault_recover()
Device/BQ769/bq76920.h                   # 增 bq76920_apply_protect()
Device/BQ769/bq76920.c                   # 新增 protect 寄存器写入与回读
Service/bms_sample_service.c             # 调用 recover 路径
tests/test_protection.c                  # 新增：PC 单元测试
```

**关键设计**

- **bms_protection_config_t**：唯一参数源（工程值），由 `board_config.h` 注入默认值；可被 EEPROM（M3）覆盖；可被 CAN/Modbus（M4/M5）只写"请求"，最终落地仍走本表。
- **阈值工程值 → 寄存器编码**：BQ76920 `PROTECT1` (RSNS, SCD_DELAY, SCD_THRESH)、`PROTECT2` (OCD_DELAY, OCD_THRESH)、`PROTECT3` (UV_DELAY, OV_DELAY)、`OV_TRIP/UV_TRIP` 必须建立一张固定查表。先按数据手册做静态 const 表，避免运行时浮点。
- **迟滞 + 持续时间**：OV/UV 在软件层加二次防抖（连续 N 次满足才置位、连续 M 次正常才清位），数值通过 `bms_protection_config_t` 注入。
- **故障恢复**：`bms_fault_recover()` 按位检查"瞬时位连续 K ms 都为 0"才清锁存；CC_READY 不进入故障流程。

**bms_protection_config_t 草案**

```c
typedef struct {
    millivolt_t  cell_ov_set_mv;        /* 4250 */
    millivolt_t  cell_ov_clr_mv;        /* 4100 -- 迟滞 */
    uint16_t     cell_ov_persist_ms;    /* 1000 */
    millivolt_t  cell_uv_set_mv;        /* 2800 */
    millivolt_t  cell_uv_clr_mv;        /* 3000 */
    uint16_t     cell_uv_persist_ms;    /* 1000 */
    milliamp_t   ocd_set_ma;            /* 20000 (放电 20A) */
    uint16_t     ocd_delay_ms;          /* 160 */
    milliamp_t   scd_set_ma;            /* 60000 (短路 60A) */
    uint16_t     scd_delay_us;          /* 200 */
    decicelsius_t ot_set_dc;            /* 600 */
    decicelsius_t ot_clr_dc;            /* 550 */
    decicelsius_t ut_set_dc;            /* -100 */
    decicelsius_t ut_clr_dc;            /* -50 */
    uint16_t     recover_persist_ms;    /* 5000 -- 故障消失多久后允许清锁存 */
} bms_protection_config_t;
```

**单元测试覆盖**

| 用例编号 | 用例 | 期望 |
| --- | --- | --- |
| UT-PROT-001 | OV 触发：cell_mv > set，持续 < persist_ms | 不触发 |
| UT-PROT-002 | OV 触发：cell_mv > set，持续 >= persist_ms | 触发并锁存 |
| UT-PROT-003 | OV 恢复：cell_mv < clr_mv，持续 < recover | 仍锁存 |
| UT-PROT-004 | OV 恢复：cell_mv < clr_mv，持续 >= recover | 清锁存 |
| UT-PROT-005 | 工程值 -> 寄存器编码：SCD 60A @ 5mΩ | 落到 SCD_THRESH 编码 0b011 (300mV) 之类 |
| UT-PROT-006 | 工程值 -> 寄存器编码：OCD 20A @ 5mΩ | OCD_THRESH 对应表项 |

#### 2.3.2 M2b：CHG/DSG 控制 + 读回 + 状态机

**文件改动**

```text
Device/BQ769/bq76920.h                   # 增 bq76920_get_fet_state()
Device/BQ769/bq76920.c                   # 控制写后强制 SYS_CTRL2 回读
Service/bms_control_service.h            # 增请求结构里的 expect_ack
Service/bms_control_service.c            # 重写 apply_locked：读回不一致 -> 回退 + 上报
Domain/bms_state_machine.c               # 状态迁移规则结合故障 + chg/dsg 实测位
App/task_battery.c                       # 控制服务节拍调整
tests/test_state_machine.c               # 新增
```

**关键设计**

- **控制请求执行三步走**：
  1. 当前快照取 `fault_flags` 与 `state`，做 Domain 检查
  2. 调 `bq76920_set_chg/set_dsg`
  3. **延迟 ≥ 5ms 后回读 SYS_CTRL2**，与期望比对；不一致 → 重试 1 次；仍不一致 → 写 SYS_CTRL2 全 0、上报 `BMS_ERR_PROTECTED`、置 `BMS_FAULT_INTERNAL`
- **回执通道**：`bms_control_service_submit()` 增加 `out_result` 回调或 result queue，CAN/Modbus 任务能拿到执行结果，避免"协议回声"假闭环。
- **状态机**：状态迁移规则与故障 + 实测 CHG/DSG 严格联动；FAULT 进入条件：`latched != NONE`；FAULT 退出条件：`latched == NONE && (recover_ack via control service)`。

**控制服务执行流程**

```text
queue receive
  -> snapshot copy
  -> if fault & cmd=enable -> reject(BMS_ERR_PROTECTED)
  -> if cmd=clear_fault    -> bq_clear + fault recover check
  -> bq_set_chg/dsg
  -> osDelay 5ms
  -> bq read SYS_CTRL2
  -> compare expect vs real
       OK  : write ack(BMS_OK) + snapshot 更新 chg/dsg
       FAIL: bq_set_chg(false)+bq_set_dsg(false)
              + raise BMS_FAULT_INTERNAL
              + ack(BMS_ERR_PROTECTED)
```

### 2.4 风险与对策（M2 专属）

| 风险 | 对策 |
| --- | --- |
| 阈值工程换算与手册位段映射错位 | 单元测试 + 写入后立刻回读 PROTECT1/2/3 |
| 控制写入与读回之间硬件还没响应 | 控制路径强制 5ms osDelay 再回读 |
| 故障锁存永远不能清 | recover_persist_ms 必须可调，且联调时打印 last_set / last_clear |
| 状态机迁移条件混乱 | 单元测试覆盖 INIT→IDLE→CHARGE→FAULT→IDLE 全路径 |
| 远程使能绕过保护 | control_service 是唯一写 BQ FET 的入口；BSP 层禁止直写 SYS_CTRL2 |

### 2.5 M2 验收钩子（对齐 M2-01 ~ M2-08）

| 验收项 | 落地证据 |
| --- | --- |
| M2-01 OV/UV 边界 | UT-PROT-001~004 + 实板模拟 |
| M2-02 OCD/SCD | 实板：1Ω 负载 + 万用表瞬时电流，触发 SCD |
| M2-03 锁存 | 重复读 SYS_STAT 仍带位 |
| M2-04 清故障 | 控制台或本地命令清，5s recover |
| M2-05/06 充放电控制 | 控制后读回 SYS_CTRL2 + 万用表测 MOS 栅极 |
| M2-07 故障态拒绝使能 | log: "reject: fault latched" + ack BMS_ERR_PROTECTED |
| M2-08 控制后读回 | bq76920_get_fet_state() 与命令一致 |

---

## 3. M3：显示、诊断、EEPROM 参数

### 3.1 目标

把系统从"调试态可见"提升到"现场可见 + 重启可恢复"。

### 3.2 范围边界

| 在 M3 做 | 不在 M3 做 |
| --- | --- |
| OLED 与 BQ769 共总线互斥（已有，要量化） | 多语言菜单 |
| `task_diag` 增字段：bq stats、heap、任务水位、最近故障 | 完整 fault history ring |
| `bms_storage_service` 真实落地 M24C02 | OTA / bootloader |
| 参数容器：magic+version+length+payload+crc | 远程参数下发（M4/M5） |
| 启动期参数加载 / CRC 失败回退默认 | 参数版本迁移（暂留 TODO） |

### 3.3 文件改动

```text
BSP/bsp_i2c.c                            # 增 bsp_i2c_take_ms / give（暴露给上层手动锁）
Device/OLED/oled_display.c               # 调用前 take 互斥（或保持现状 + 上层节流）
App/task_diag.c                          # 加字段：bq stats、heap、task wm、fault summary
Service/bms_storage_service.h            # 新增完整接口
Service/bms_storage_service.c            # 新增 M24C02 读写 + 容器协议
Device/EEPROM/m24c02.c/h                 # 新增
Common/storage_container.c/h             # 新增 magic/version/length/payload/crc
App/app_main.c                           # 启动时尝试加载参数；CRC 错误 -> log + default
tests/test_storage_container.c           # PC 单测
```

### 3.4 EEPROM 容器格式

```text
+------+------+------+--------+-----+
|magic |ver   |length|payload |crc16|
| 4B   | 2B   | 2B   | N B    | 2B  |
+------+------+------+--------+-----+

magic = 0xB6D1A55A
ver   = 0x0001
length = sizeof(payload) (不含 header/crc)
crc16  = CRC16-CCITT over [magic..payload]
```

存储 `bms_protection_config_t` 与 `device_address_t`、`comm_config_t` 等。

### 3.5 关键设计

- **加载时机**：`app_main -> services_init` 后、tasks_create 前调 `bms_storage_service_load_protection()`，把 EEPROM 中的参数注入 protection_config；失败/CRC 错则回退默认并打 log。
- **保存时机**：仅 CAN/Modbus（M4/M5 后）写入参数请求时显式调用；M3 内部不自动写。
- **互斥**：M24C02 / BQ769 / OLED 共 I2C，`bsp_i2c_write/read` 内部已有 mutex。EEPROM 写后必须 5ms ACK polling，避免写期间被 OLED 抢占。

### 3.6 诊断日志字段（task_diag）

```text
[DIAG] heap=12345 tick=678901
[DIAG] bq xfer=1000 crc=0 nack=0 to=0 gain=380uV off=0mV
[DIAG] wm: bat=120 ctrl=200 disp=180 diag=240
[DIAG] last_fault=0x00 latched_for=0ms state=IDLE
```

### 3.7 验收钩子（M3-01 ~ M3-06）

| 验收项 | 落地证据 |
| --- | --- |
| M3-01/02 OLED | 长期稳定，字段完整 |
| M3-03 不抢采样 | task_diag 报告 bq xfer 计数稳定增长，无 timeout 抖动 |
| M3-04 诊断完整 | 上面 4 行日志稳定 |
| M3-05/06 EEPROM | 重启加载 OK；故意破坏 1B 后回退默认 |

---

## 4. M4：CAN 控制与状态回传

### 4.1 目标

实现需求文档第 6 节定义的命令帧 + 建议状态帧的**真实闭环**。

### 4.2 范围边界

| 在 M4 做 | 不在 M4 做 |
| --- | --- |
| `bsp_can` 真实初始化 + 过滤器 + 收发 | CANopen / J1939 |
| 命令帧 `0x01 / 0x02` | DBC 文件生成 |
| 状态帧 `0x101 / 0x102 / 0x1FF` | bootloader CAN |
| 控制请求经 `bms_control_service`，取得真实 ack | 多设备总线协议 |
| 非法长度 / 非法值 / 故障态拒绝 | 总线诊断 OBD |

### 4.3 文件改动

```text
BMS-motor.ioc                            # 启用 bxCAN，500kbps，PA11/PA12
BSP/bsp_can.h/c                          # 重写：filter + send + recv + stats
App/task_can.c                           # 重写：recv -> 校验 -> submit -> 回执
Service/bms_comm_service.h               # 增 can 状态帧打包接口（与 modbus 共用）
Service/bms_comm_service.c               # 周期打包 0x101/0x102
Common/bms_can_frames.h                  # 新增：CAN ID / DLC / 字段定义
tests/test_can_frames.c                  # 帧打包/解包 PC 单测
```

### 4.4 CAN 报文表

| ID | 方向 | DLC | 字段 | 含义 |
| --- | --- | --- | --- | --- |
| `0x01` | RX | 1 | `data[0]=0/1` | 关/开充电 |
| `0x02` | RX | 1 | `data[0]=0/1` | 关/开放电 |
| `0x101` | TX | 8 | `pack_mv (u16) | current_ma (s32) | soc (u8) | state (u8)` | 状态摘要，1Hz |
| `0x102` | TX | 8 | `temp_dc (s16) | fault_flags (u32) | chg_dsg (u8) | reserved (u8)` | 诊断，1Hz |
| `0x1FF` | TX | 8 | `req_id (u32) | bms_error (s8) | cmd (u8) | reserved (u16)` | 命令回执 |

### 4.5 关键设计

- **接收路径**：`HAL_CAN_RxFifo0MsgPendingCallback -> 队列 -> task_can 读 -> 帧校验 -> bms_control_service_submit -> 等 ack 回执 -> 通过 `0x1FF` 发回**
- **发送路径**：`task_can` 周期 1Hz 拉快照，打包 0x101/0x102 发出
- **过滤器**：bxCAN filter bank 0 配置 `0x01/0x02` 标准帧白名单
- **拒绝逻辑**：DLC 不符、值非 0/1 → 直接发 `0x1FF, err=BMS_ERR_PARAM`，**不进 control 队列**

### 4.6 关键代码骨架

```c
typedef struct {
    uint32_t id;
    uint8_t  dlc;
    uint8_t  data[8];
} can_frame_t;

/* task_can 主循环 */
for (;;) {
    can_frame_t f;
    if (bsp_can_recv(&f, portMAX_DELAY) != BMS_OK) continue;

    bms_control_request_t req = {0};
    bms_error_t pre = parse_command(&f, &req);
    if (pre != BMS_OK) {
        send_ack(f.id, 0, pre, BMS_CMD_NONE);
        continue;
    }
    req.source = BMS_REQ_SRC_CAN;
    req.req_id = next_req_id();

    bms_error_t e = bms_control_service_submit_sync(&req, 50);
    send_ack(req.req_id, req.cmd, e);
}
```

### 4.7 验收钩子（M4-01 ~ M4-08）

| 验收项 | 落地证据 |
| --- | --- |
| M4-01 初始化 | CAN analyzer 看到节点上线 |
| M4-02 过滤 | 非目标 ID 不进 task |
| M4-03/04 控制 | 发 0x01/0x02，0x1FF 回 BMS_OK，状态帧实际变化 |
| M4-05/06 拒绝 | DLC=8 或 data[0]=2，0x1FF 回 BMS_ERR_PARAM |
| M4-07 故障拒绝 | 锁存期间发 0x01 enable，0x1FF 回 BMS_ERR_PROTECTED |
| M4-08 状态回传 | 1Hz 0x101/0x102 字段对得上 OLED |

---

## 5. M5：RS485 / Modbus RTU

### 5.1 目标

在 M4 之上接入 Modbus RTU 从站，把状态读取、受控写入、参数维护拉到工业上位机能直接对接的口径。

### 5.2 范围边界

| 在 M5 做 | 不在 M5 做 |
| --- | --- |
| UART2 DMA + IDLE 接收 | Modbus TCP |
| RTU 帧识别 + CRC16 + t3.5 | ASCII Modbus |
| FC 0x03/0x04 读寄存器 | FC 0x14/0x15 文件 |
| FC 0x06/0x10 写寄存器 | FC 0x17 read/write multiple |
| 寄存器映射表 | 设备发现协议 |

### 5.3 文件改动

```text
BMS-motor.ioc                            # USART2 启用 DMA RX + IDLE 中断
BSP/bsp_uart_rs485.h/c                   # 新增：DMA + IDLE + RTS DE/RE
Common/modbus_crc.h/c                    # 新增 CRC16
Service/bms_comm_service.c               # 扩展 modbus 帧分发
App/task_modbus.c                        # 重写：从队列取帧 -> 解析 -> 响应
Service/modbus_slave.h/c                 # 新增 RTU 状态机
Common/bms_modbus_map.h                  # 寄存器地址映射常量
tests/test_modbus_slave.c                # PC 单测
```

### 5.4 寄存器映射（草案）

| 地址 | 类型 | 含义 |
| --- | --- | --- |
| `0x0000-0x0004` | Input | `cell_mv[0..4]` |
| `0x0010` | Input | `pack_mv` |
| `0x0011-0x0012` | Input | `current_ma` (32-bit, hi/lo) |
| `0x0013` | Input | `temp_dc` |
| `0x0014` | Input | `soc` |
| `0x0015` | Input | `state` |
| `0x0016-0x0017` | Input | `fault_flags` (32-bit) |
| `0x0100` | Holding | 控制命令（0=disable_chg, 1=enable_chg, 2=disable_dsg, 3=enable_dsg, 4=clear_fault） |
| `0x0200-0x021F` | Holding | 保护参数（写入后请求落库） |

### 5.5 关键设计

- **DMA + IDLE**：UART RX DMA Circular + IDLE 中断；IDLE 中断里只发 `xQueueSendFromISR(rx_queue, ...)` 投递「指针 + 长度」，不做解析。
- **t3.5 间隔判定**：IDLE 中断到达即视作一帧结束（115200bps 下 t3.5 ≈ 305us，IDLE 等价）。
- **CRC16**：CRC-16/MODBUS（poly 0xA001 反射，init 0xFFFF）。
- **写命令的安全闸**：FC 0x06/0x10 写 0x0100 寄存器 → 翻译为 `bms_control_request_t` → 仍走 `bms_control_service_submit`，**不允许直接动 BQ FET**。
- **ISR 边界**：协议解析全在 `task_modbus` 中；ISR 只投递。用 SystemView / GPIO 翻转抓 ISR 时间证明。

### 5.6 验收钩子（M5-01 ~ M5-07）

| 验收项 | 落地证据 |
| --- | --- |
| M5-01 DMA 接收 | wireshark/串口抓包对 vs 入队长度一致 |
| M5-02 RTU 帧识别 | 连续发 2 帧间隔 <1ms 拒绝 |
| M5-03 CRC16 | 改 1B CRC → 异常码或丢弃 |
| M5-04 读寄存器 | 上位机读 0x0000~0x0017 与 OLED 一致 |
| M5-05 写寄存器 | 故障时写 0x0100=1 → 异常或拒绝 ack |
| M5-06 异常码 | 写 0x9999 → 异常码 02 (illegal addr) |
| M5-07 ISR 边界 | GPIO 翻转 + 示波器：ISR < 50us |

---

## 6. M6：LoRa 遥测

### 6.1 目标

基于 LLCC68 + 433M 链路，做"只读遥测 + 受限远程控制"，不破坏前面已建立的安全主链路。

### 6.2 范围边界

| 在 M6 做 | 不在 M6 做 |
| --- | --- |
| LLCC68 SPI 收发驱动 | LoRaWAN 协议栈 |
| 周期遥测包（电压/电流/温度/SOC/故障） | OTA |
| 故障事件上报 | mesh 网络 |
| 远程控制：仅"清故障"和"查询" | 远程使能 CHG/DSG（默认禁止） |
| 受签名/序列号校验的命令包 | 完整加密协议 |

### 6.3 文件改动

```text
BMS-motor.ioc                            # SPI1 + 中断 + 复位/忙脚
BSP/bsp_spi.c                            # 完善
Device/LoRa/llcc68.h/c                   # 新增 SX126x 驱动子集
App/task_lora.h/c                        # 新增任务
Service/bms_telemetry_service.h/c        # 周期打包 + 入 LoRa 发送队列
Common/bms_lora_frames.h                 # 新增帧定义
```

### 6.4 帧定义（草案）

| 类型 | 字段 | 周期 |
| --- | --- | --- |
| TELEMETRY | seq(u16) + cell[5]+pack+current+temp+soc+state+flags | 10s |
| ALARM | seq + fault_flags + state + timestamp | 事件触发 |
| QUERY | seq + query_id | 远端请求 |
| RESPONSE | seq + query_id + payload | 应答 |

### 6.5 关键设计

- **绝不暴露 ENABLE_CHG / ENABLE_DSG 给 LoRa**：在 `bms_control_service` 增 `source` 白名单检查，LoRa 源仅允许 `CLEAR_FAULT / NONE`。
- **采样优先级**：LoRa 任务优先级 ≤ Display；SPI 操作不能持锁穿越 200ms 采样节拍。

### 6.6 验收钩子（M6-01 ~ M6-05）

| 验收项 | 落地证据 |
| --- | --- |
| M6-01 链路 | 收发各 100 包丢包率 < 5% |
| M6-02/03 周期上报 / 故障 | 上位机连续 10 分钟无核心字段缺失 |
| M6-04 远程控制限制 | 发 ENABLE_CHG 包 → 被 source 白名单拒绝 |
| M6-05 不扰主链路 | bq xfer 计数稳定 |

---

## 7. 横切关注点（贯穿 M2-M6）

### 7.1 PC 侧单元测试规范

- 框架：Unity + Ceedling（或 CMake CTest + 简易断言）
- 覆盖范围：`Common/`、`Domain/`、纯函数 Service 子集（含 modbus / can frame 打包）
- 覆盖率目标：到 M5 时关键模块 ≥ 70% 行覆盖
- 触发：本地 `make test`；后续 CI 接 GitHub Actions / Gitea Runner

### 7.2 控制路径不变量

> 全工程**仅** `bms_control_service.c` 允许调用 `bq76920_set_chg/set_dsg/clear_faults`。

任何新增任务/协议层若直接调这三个函数都视作违规。审查清单条目固定。

### 7.3 日志与故障码统一

- 错误码统一来自 `bms_error.h`；新增需追加 enum + 文档
- 日志前缀固定：`[APP] [BOARD] [BSP] [BQ769] [PROT] [CTRL] [DISP] [DIAG] [CAN] [MB] [LORA] [STOR]`

### 7.4 仪器与电池资源前置

每个里程碑启动前必须确认：

| 里程碑 | 仪器 | 电池 |
| --- | --- | --- |
| M2 | 万用表 + 电子负载（≥ 50A 瞬态）+ 示波器 | 5 串实测电池或可调直流源 |
| M3 | 万用表 + 串口分析 | 同上 |
| M4 | CAN analyzer / USB-CAN | 同上 |
| M5 | USB-RS485 + Modbus poll | 同上 |
| M6 | LoRa 上位机 + 频谱分析（可选） | 同上 |

不齐则降级为"看寄存器"，违反验收规则（见验收清单第 1 节）。

---

## 8. 当下立刻执行的任务清单（W1）

> M1 通过后，进入 M2 编码前必须完成的 6 项。逐项打勾后再切 M2a。

- [ ] P-M1.1 阈值工程换算：写 `Domain/bms_protection_config.[ch]`，建立工程值 → 寄存器编码映射表
- [ ] P-M1.2 SHUNT 实测：用万用表四线测量实板 Rsense，更新 `BOARD_SHUNT_RESISTOR_MICRO_OHM` 并在 `docs/BMS-M1-联调实测记录.md` 留证
- [ ] P-M1.3 静态零点：上电 60s 记录 `current_ma` 漂移区间，落到 `BOARD_CC_ZERO_DEADBAND_MA`
- [ ] P-M1.4 CHG/DSG 极性：万用表测 MOS 栅极，确认软件 ON ↔ 硬件导通对齐，归档实测记录
- [ ] 建立 `tests/test_protection.c` 和 `tests/test_state_machine.c` 骨架（即使初版只有 1 个 dummy 用例）
- [ ] 在 `task_diag` 增加 `gain/offset/Rsense/zero_deadband` 启动一次性日志，便于现场核对

完成上述 6 项后，再进入 M2a 编码。

---

## 9. 文档维护规则

- 每个里程碑完成 → 更新本文件对应小节末尾的 `verified: <date>` 字段
- 与本计划相关的实测数据 → 单独建 `docs/BMS-Mx-联调实测记录.md`
- 大幅偏离本计划（增删里程碑、调整优先级） → 同步更新 `docs/BMS-开发计划与阶段执行清单.md` 与 `docs/BMS-里程碑验收表与联调测试清单.md`，保持三份文档一致

---

## 相关链接

- [[BMS-需求规格说明]]
- [[BMS-开发计划与阶段执行清单]]
- [[BMS-里程碑验收表与联调测试清单]]
- [[BMS-CubeMX与FreeRTOS软件架构设计]]
- [[BMS-Modbus RTU通信模块设计]]
- [[BMS-芯片资料与接口约束]]
