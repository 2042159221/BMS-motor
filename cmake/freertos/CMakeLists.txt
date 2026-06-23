# cmake/freertos/CMakeLists.txt
# FreeRTOS Kernel V202212.01 装配（GCC ARM Cortex-M3 端口）
#
# 仅装配 source/、portable/MemMang/heap_4.c 与 portable/GCC/ARM_CM3。
# 不引入 portable/RVDS/（仅 Keil ARMCC 兼容）。

cmake_minimum_required(VERSION 3.22)

set(FREERTOS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../FreeRTOS)

add_library(freertos STATIC
    ${FREERTOS_ROOT}/source/croutine.c
    ${FREERTOS_ROOT}/source/event_groups.c
    ${FREERTOS_ROOT}/source/list.c
    ${FREERTOS_ROOT}/source/queue.c
    ${FREERTOS_ROOT}/source/stream_buffer.c
    ${FREERTOS_ROOT}/source/tasks.c
    ${FREERTOS_ROOT}/source/timers.c
    ${FREERTOS_ROOT}/portable/MemMang/heap_4.c
    ${FREERTOS_ROOT}/portable/GCC/ARM_CM3/port.c
)

target_include_directories(freertos PUBLIC
    ${FREERTOS_ROOT}/include
    ${FREERTOS_ROOT}/portable/GCC/ARM_CM3
)

# FreeRTOS 内部需要 stdint 等 HAL 通用宏；通过 stm32cubemx INTERFACE 复用编译宏与平台头。
target_link_libraries(freertos PUBLIC stm32cubemx)
