#include "Hardware_Timer.h"
#include "SC95F8x1xB_C.H"
#include "co.h"
#include "types.h"

/* --------------------------------- Timer0 --------------------------------- */
// 1ms@32MHz 重载值 = 65536 - 32000 = 33536 = 0x8300
#define TIMER0_TH0_RELOAD 0x83
#define TIMER0_TL0_RELOAD 0x00

/**
 * @brief 初始化Timer0作为系统滴答定时器
 * @note  定时器配置：
 * - 工作模式：16位定时器 (模式1)
 * - 时钟源：系统时钟32MHz
 * - 定时周期：1ms
 * - 重载值：0x8300 (65536 - 32000)
 * - 中断优先级：低
 * @warning 此函数会立即启动定时器并使能中断
 */
static void Timer0_Init() {
    TMOD   |=  0x01;              // 设置定时器工作模式1（16位定时器）
    TMCON  |=  0x01;              // 设置定时器时钟源为系统时钟
    IPT0   =   0;                 // 设置定时器中断优先级：0->低 1->高
    TF0    =   0;                 // 清除定时器中断标志位
    TH0    =   TIMER0_TH0_RELOAD; // 向上计数,溢出时间1ms，重载值 = 65536 - 32000 = 0x8300
    TL0    =   TIMER0_TL0_RELOAD; // 定时器初值设置为0x8300
    ET0    =   1;                 // 使能定时器中断
    TR0    =   1;                 // 启动定时器
}

/**
 * @brief Timer0中断服务程序
 */
void Timer0_ISR(void) interrupt 1 {
    co_tick_inc();
    TH0 = TIMER0_TH0_RELOAD;
    TL0 = TIMER0_TL0_RELOAD;
}

/**
 * @brief 初始化硬件定时器
 */
void Hardware_InitTimer(void) {
    Timer0_Init();
}