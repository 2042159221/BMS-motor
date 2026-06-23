/*
 * FreeRTOS Kernel V202212.01 (GCC ARM Cortex-M3 port)
 * SPDX-License-Identifier: MIT
 *
 * 本文件由项目从 FreeRTOS 官方 GCC ARM_CM3 端口移植适配，未做硬件相关魔改。
 * 替代位置：FreeRTOS/portable/RVDS/portmacro.h（RVDS 端口面向 Keil ARMCC，与 GNU Arm
 * 工具链不兼容）。
 */
#ifndef PORTMACRO_H
#define PORTMACRO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Type definitions. */
#define portCHAR        char
#define portFLOAT       float
#define portDOUBLE      double
#define portLONG        long
#define portSHORT       short
#define portSTACK_TYPE  uint32_t
#define portBASE_TYPE   long

typedef portSTACK_TYPE   StackType_t;
typedef long             BaseType_t;
typedef unsigned long    UBaseType_t;

#if( configUSE_16_BIT_TICKS == 1 )
    typedef uint16_t TickType_t;
    #define portMAX_DELAY ( TickType_t ) 0xffff
#else
    typedef uint32_t TickType_t;
    #define portMAX_DELAY ( TickType_t ) 0xffffffffUL
    #define portTICK_TYPE_IS_ATOMIC 1
#endif

/* Architecture specifics. */
#define portSTACK_GROWTH            ( -1 )
#define portTICK_PERIOD_MS          ( ( TickType_t ) 1000 / configTICK_RATE_HZ )
#define portBYTE_ALIGNMENT          8

/* Scheduler utilities. */
extern void vPortYield( void );
#define portNVIC_INT_CTRL_REG       ( *( ( volatile uint32_t * ) 0xe000ed04 ) )
#define portNVIC_PENDSVSET_BIT      ( 1UL << 28UL )
#define portYIELD()                 vPortYield()
#define portEND_SWITCHING_ISR( xSwitchRequired ) \
    do { if( xSwitchRequired != pdFALSE ) portYIELD(); } while( 0 )
#define portYIELD_FROM_ISR( x )     portEND_SWITCHING_ISR( x )

/* Critical section management. */
extern void vPortEnterCritical( void );
extern void vPortExitCritical( void );

#define portSET_INTERRUPT_MASK_FROM_ISR()       ulPortRaiseBASEPRI()
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )  vPortSetBASEPRI( x )
#define portDISABLE_INTERRUPTS()                vPortRaiseBASEPRI()
#define portENABLE_INTERRUPTS()                 vPortSetBASEPRI( 0 )
#define portENTER_CRITICAL()                    vPortEnterCritical()
#define portEXIT_CRITICAL()                     vPortExitCritical()

/* Tickless idle / low power. */
#ifndef portSUPPRESS_TICKS_AND_SLEEP
    extern void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime );
    #define portSUPPRESS_TICKS_AND_SLEEP( xExpectedIdleTime ) vPortSuppressTicksAndSleep( xExpectedIdleTime )
#endif

/* Task function macros. */
#define portTASK_FUNCTION_PROTO( vFunction, pvParameters ) void vFunction( void *pvParameters )
#define portTASK_FUNCTION( vFunction, pvParameters )       void vFunction( void *pvParameters )

#define portNOP()
#define portINLINE              __inline
#ifndef portFORCE_INLINE
    #define portFORCE_INLINE    inline __attribute__(( always_inline ))
#endif

portFORCE_INLINE static void vPortSetBASEPRI( uint32_t ulNewMaskValue )
{
    __asm volatile
    (
        "   msr basepri, %0 " :: "r" ( ulNewMaskValue ) : "memory"
    );
}

portFORCE_INLINE static uint32_t ulPortRaiseBASEPRI( void )
{
    uint32_t ulOriginalBASEPRI, ulNewBASEPRI;
    __asm volatile
    (
        "   mrs %0, basepri                                 \n"
        "   mov %1, %2                                      \n"
        "   msr basepri, %1                                 \n"
        "   isb                                             \n"
        "   dsb                                             \n"
        : "=r" ( ulOriginalBASEPRI ), "=r" ( ulNewBASEPRI )
        : "i" ( configMAX_SYSCALL_INTERRUPT_PRIORITY )
        : "memory"
    );
    return ulOriginalBASEPRI;
}

portFORCE_INLINE static void vPortRaiseBASEPRI( void )
{
    uint32_t ulNewBASEPRI;
    __asm volatile
    (
        "   mov %0, %1                                      \n"
        "   msr basepri, %0                                 \n"
        "   isb                                             \n"
        "   dsb                                             \n"
        : "=r" ( ulNewBASEPRI )
        : "i" ( configMAX_SYSCALL_INTERRUPT_PRIORITY )
        : "memory"
    );
}

#ifdef __cplusplus
}
#endif

#endif /* PORTMACRO_H */
