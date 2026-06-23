/**
 * @file app_main.h
 * @brief 项目入口：由 Core/Src/main.c 在 USER CODE BEGIN 2 中调用。
 *
 * app_main() 内部按顺序：
 *   1) 初始化 BSP / Service；
 *   2) 创建 FreeRTOS 任务；
 *   3) 启动调度器（不会返回）。
 */
#ifndef APP_MAIN_H
#define APP_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

void app_main(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_MAIN_H */
