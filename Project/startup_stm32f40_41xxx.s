; Minimal STM32F407ZG startup code for ARM Compiler 5 / Keil MDK.
; Vector slots not used by this firmware safely enter Default_Handler.

Stack_Size      EQU     0x00000800
                AREA    STACK, NOINIT, READWRITE, ALIGN=3
Stack_Mem       SPACE   Stack_Size
__initial_sp
                EXPORT  __initial_sp

Heap_Size       EQU     0x00000000
                AREA    HEAP, NOINIT, READWRITE, ALIGN=3
                EXPORT  __heap_base
                EXPORT  __heap_limit
__heap_base
Heap_Mem        SPACE   Heap_Size
__heap_limit

                PRESERVE8
                THUMB

                AREA    RESET, DATA, READONLY
                EXPORT  __Vectors
                EXPORT  __Vectors_End
                EXPORT  __Vectors_Size
                IMPORT  SVC_Handler
                IMPORT  PendSV_Handler
                IMPORT  SysTick_Handler
                IMPORT  NMI_Handler
                IMPORT  HardFault_Handler
                IMPORT  MemManage_Handler
                IMPORT  BusFault_Handler
                IMPORT  UsageFault_Handler
                IMPORT  DebugMon_Handler

__Vectors       DCD     __initial_sp
                DCD     Reset_Handler
                DCD     NMI_Handler, HardFault_Handler, MemManage_Handler
                DCD     BusFault_Handler, UsageFault_Handler
                DCD     0, 0, 0, 0
                DCD     SVC_Handler, DebugMon_Handler, 0, PendSV_Handler, SysTick_Handler
                ; IRQ 0..9
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                ; IRQ 10: EXTI4
                DCD     Default_Handler
                ; IRQ 11..39
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler
                ; IRQ 40: EXTI15_10
                DCD     Default_Handler
                ; IRQ 41..81 (remaining STM32F40x/41x interrupts)
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler
                DCD     Default_Handler
__Vectors_End
__Vectors_Size  EQU     __Vectors_End - __Vectors

                AREA    |.text|, CODE, READONLY
Reset_Handler   PROC
                EXPORT  Reset_Handler [WEAK]
                IMPORT  SystemInit
                IMPORT  __main
                LDR     R0, =SystemInit
                BLX     R0
                LDR     R0, =__main
                BX      R0
                ENDP

Default_Handler PROC
                EXPORT  Default_Handler [WEAK]
default_loop
                B       default_loop
                ENDP

                ALIGN
                END
