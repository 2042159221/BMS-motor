# cmake/user/CMakeLists.txt
# 项目自研分层：Board / BSP / Device / Service / Domain / App / Common
# 作为 STATIC 库链接到主可执行；不依赖 CubeMX 生成区的 USER CODE 区。

cmake_minimum_required(VERSION 3.22)

set(USER_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
option(BMS_OLED_BACKEND_ENABLED "Enable real OLED backend; requires CubeMX I2C2/PB10/PB11 support" OFF)

set(BMS_USER_SOURCES
    ${USER_ROOT}/Common/crc8.c
    ${USER_ROOT}/Common/ring_buffer.c

    ${USER_ROOT}/Board/board_init.c

    ${USER_ROOT}/BSP/bsp_time.c
    ${USER_ROOT}/BSP/bsp_log.c
    ${USER_ROOT}/BSP/bsp_i2c.c
    ${USER_ROOT}/BSP/bsp_can.c
    ${USER_ROOT}/BSP/bsp_spi.c
    ${USER_ROOT}/BSP/bsp_gpio.c

    ${USER_ROOT}/Device/BQ769/bq76920.c
    ${USER_ROOT}/Device/BQ769/bq76920_regs.c
    ${USER_ROOT}/Device/OLED/oled_display.c

    ${USER_ROOT}/Domain/bms_protection.c
    ${USER_ROOT}/Domain/bms_state_machine.c
    ${USER_ROOT}/Domain/bms_soc.c
    ${USER_ROOT}/Domain/bms_fault.c

    ${USER_ROOT}/Service/bms_sample_service.c
    ${USER_ROOT}/Service/bms_control_service.c
    ${USER_ROOT}/Service/bms_comm_service.c
    ${USER_ROOT}/Service/bms_display_service.c
    ${USER_ROOT}/Service/bms_storage_service.c

    ${USER_ROOT}/App/app_main.c
    ${USER_ROOT}/App/app_hooks.c
    ${USER_ROOT}/App/task_battery.c
    ${USER_ROOT}/App/task_can.c
    ${USER_ROOT}/App/task_modbus.c
    ${USER_ROOT}/App/task_display.c
    ${USER_ROOT}/App/task_diag.c
)

if(BMS_OLED_BACKEND_ENABLED)
    list(APPEND BMS_USER_SOURCES
        ${USER_ROOT}/Device/OLED/Int_OLED.c
    )
endif()

add_library(bms_user STATIC ${BMS_USER_SOURCES})

target_include_directories(bms_user PUBLIC
    ${USER_ROOT}/Common
    ${USER_ROOT}/Board
    ${USER_ROOT}/BSP
    ${USER_ROOT}/Device
    ${USER_ROOT}/Device/BQ769
    ${USER_ROOT}/Device/OLED
    ${USER_ROOT}/Domain
    ${USER_ROOT}/Service
    ${USER_ROOT}/App
)

if(BMS_OLED_BACKEND_ENABLED)
    target_compile_definitions(bms_user PUBLIC BMS_OLED_BACKEND_ENABLED=1)
else()
    target_compile_definitions(bms_user PUBLIC BMS_OLED_BACKEND_ENABLED=0)
endif()

target_link_libraries(bms_user PUBLIC
    stm32cubemx    # HAL 头与编译宏（USE_HAL_DRIVER / STM32F103xB）
    freertos
)
