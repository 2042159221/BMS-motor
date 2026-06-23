/**
 * @file app_main.c
 * @brief 顶层装配：BSP/Service 初始化 → 任务创建 → 启动调度器。
 *
 * 注意：vTaskStartScheduler() 正常情况下不会返回；返回意味着堆/栈分配失败。
 */
#include "app_main.h"
#include "FreeRTOS.h"
#include "task.h"

#include "bsp_log.h"
#include "bsp_time.h"
#include "bsp_i2c.h"
#include "bsp_can.h"
#include "bsp_spi.h"
#include "bsp_gpio.h"

#include "board_init.h"

#include "bms_sample_service.h"
#include "bms_control_service.h"
#include "bms_comm_service.h"
#include "bms_display_service.h"
#include "bms_storage_service.h"

#include "task_battery.h"
#include "task_can.h"
#include "task_modbus.h"
#include "task_display.h"
#include "task_diag.h"

static void platform_init(void)
{
    bsp_gpio_init();
    bsp_log_init();
    bsp_i2c_init();
    bsp_can_init();
    bsp_spi_init();

    (void)board_init_safe_defaults();
}

static void services_init(void)
{
    (void)bms_sample_service_init();
    (void)bms_control_service_init();
    (void)bms_comm_service_init();
    (void)bms_display_service_init();
    (void)bms_storage_service_init();
}

static void tasks_create(void)
{
    /* 优先级：Diag < Display < Battery < Control（控制最高）。
     * 阶段 1 只必建 Battery / Display / Diag；CAN / Modbus 任务保留入口。 */
    xTaskCreate(task_battery_entry, "battery", 256, NULL, 3, NULL);
    xTaskCreate(task_can_entry,     "can",     256, NULL, 4, NULL);
    xTaskCreate(task_modbus_entry,  "modbus",  256, NULL, 3, NULL);
    xTaskCreate(task_display_entry, "display", 256, NULL, 2, NULL);
    xTaskCreate(task_diag_entry,    "diag",    256, NULL, 1, NULL);
}

void app_main(void)
{
    platform_init();
    bsp_log_write("\r\n[APP] BMS-motor boot\r\n");

    services_init();
    tasks_create();

    vTaskStartScheduler();

    /* 不应到达此处；若到达说明 idle/timer 任务创建失败 */
    bsp_log_write("[APP] scheduler exited!\r\n");
    for (;;) { }
}
