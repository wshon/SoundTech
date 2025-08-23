/*---------------------------------------------------------------------*/
/* --- STC MCU Limited ------------------------------------------------*/
/* --- STC 1T Series MCU Demo Programme -------------------------------*/
/* --- Mobile: (86)13922805190 ----------------------------------------*/
/* --- Fax: 86-0513-55012956,55012947,55012969 ------------------------*/
/* --- Tel: 86-0513-55012928,55012929,55012966 ------------------------*/
/* --- Web: www.STCMCU.com --------------------------------------------*/
/* --- Web: www.STCMCUDATA.com  ---------------------------------------*/
/* --- QQ:  800003751 -------------------------------------------------*/
/* 如果要在程序中使用此代码,请在程序中注明使用了STC的资料及程序            */
/*---------------------------------------------------------------------*/

#include "config.h"
#include "GPIO.h"
#include "delay.h"
#include "cx588.h"

#ifndef __SDCC
#include <lint.h>
#error "This header file must be used for SDCC compiler !"
#endif
#include <compiler.h>

/******************	定义版本号	****************/
#define BOARD_VER 1

/******************	定义歌曲信息	****************/
#define MAX_SOUND 14

/******************	定义按键引脚	****************/
#define BTN_PIN    P32
#define MOTORA_PIN P54
#if BOARD_VER == 1
#warning "warning"
#define MOTORB_PIN P55
#elif BOARD_VER == 2
#define BUSY_PIN P55
#else
#error "Unsupported BOARD_VER"
#endif

/******************	定义唤醒源	****************/
#define BTNPRESS  0x01
#define PLAYING   0x02
#define STOPED    0x03
#define WAKETIMER 0xFE
#define UNKNOWN   0xFF

/***************	功能说明	****************

本例程基于STC8H8K64U为主控芯片的实验箱8进行编写测试，STC8G、STC8H系列芯片可通用参考.

下载时, 选择时钟 24MHz (可以在配置文件"config.h"中修改).

******************************************/

/*************	本地变量声明	**************/
__bit playing = 0;
u8 isr_source = 0xFF;
u8 play_index = 1;
#ifndef BUSY_PIN
u8 wakeup_timer_count = 0;
#endif // BUSY_PIN

/*************	本地函数声明	**************/

/**
 * 唤醒CX588
 */
void wakeup_player(void)
{
    Wakeup_CX588();
    delay_ms(10);
}

/**
 * 休眠CX588
 */
void sleep_player(void)
{
    Sleep_CX588();
}

/**
 * 播放当前歌曲
 */
void play(void)
{
    Line_1A_CXN588(play_index);
    playing = 1;
    MOTORA_PIN = 1;
}

/**
 * 选择下一首
 */
void next(void)
{
    play_index++;
    if (play_index > MAX_SOUND) play_index = 1;
}

#ifndef BUSY_PIN
/**
 * 设置唤醒定时器
 */
#define set_wakeup_timer(x, y) \
    wakeup_timer_count = (x);  \
    isr_source = WAKETIMER;    \
    WakeTimerSet((y));         \
    continue

#endif // BUSY_PIN

/*************  外部函数和变量声明 *****************/

/******************** IO配置函数 **************************/
void GPIO_config(void)
{
    GPIO_InitTypeDef GPIO_ISP;        // 结构定义
    GPIO_ISP.Pin = GPIO_Pin_2;        // 指定要初始化的IO,
    GPIO_ISP.Mode = GPIO_PullUp;      // 指定IO的输入或输出方式
    GPIO_Inilize(GPIO_P3, &GPIO_ISP); // 初始化

    GPIO_InitTypeDef GPIO_1Line;        // 结构定义
    GPIO_1Line.Pin = GPIO_Pin_3;        // 指定要初始化的IO,
    GPIO_1Line.Mode = GPIO_PullUp;      // 指定IO的输入或输出方式
    GPIO_Inilize(GPIO_P3, &GPIO_1Line); // 初始化

    GPIO_InitTypeDef GPIO_MotorA;
    GPIO_MotorA.Pin = GPIO_Pin_4;
    GPIO_MotorA.Mode = GPIO_OUT_PP;
    GPIO_Inilize(GPIO_P5, &GPIO_MotorA);
    MOTORA_PIN = 0;

#ifdef MOTORB_PIN
    GPIO_InitTypeDef GPIO_MotorB;
    GPIO_MotorB.Pin = GPIO_Pin_5;
    GPIO_MotorB.Mode = GPIO_OUT_PP;
    GPIO_Inilize(GPIO_P5, &GPIO_MotorB);
    MOTORB_PIN = 0;
#endif
#ifdef BUSY_PIN
    GPIO_InitTypeDef GPIO_Busy;        // 结构定义
    GPIO_Busy.Pin = GPIO_Pin_5;        // 指定要初始化的IO,
    GPIO_Busy.Mode = GPIO_HighZ;       // 指定IO的输入或输出方式
    GPIO_Inilize(GPIO_P5, &GPIO_Busy); // 初始化
#endif                                 // BUSY_PIN
}

/******************** 中断配置函数 **************************/
void Ext_Init(void)
{
    INT0_Fall();
    INT0_Enable();
}

/******************** 中断服务函数 **************************/
void INT0_Isr(void) __interrupt INT0_VECTOR
{
    INT0_Disable();
    delay_ms(10);
    if (BTN_PIN == 0) {
        isr_source = BTNPRESS;
        while (BTN_PIN == 0);
        delay_ms(10);
    }
    INT0_Enable();
}

#ifdef BUSY_PIN
void INT3_Isr(void) __interrupt INT3_VECTOR
{
    if (playing == 1 && BUSY_PIN == 0) {
        playing = 0;
        isr_source = STOPED;
    }
}

#endif

/******************** 主函数 **************************/
void main(void)
{
    GPIO_config();
    Ext_Init();
    EA = 1; // Enable all interrupt
    while (1) {
        MCU_POWER_DOWN();
        delay_ms(1); // 延时1ms确保能拿到唤醒源
        switch (isr_source) {
            case BTNPRESS: {
                wakeup_player();
#ifdef BUSY_PIN
                if (BUSY_PIN == 0) {
                    next();
                }
                play();
#else
                next();
                play();
                set_wakeup_timer(2, 32767); // 设置唤醒定时器运行2次，每次 32767（16秒）
#endif
            }
#ifdef BUSY_PIN
            case STOPED: {
                MOTORA_PIN = 0;
                sleep_player();
                break;
            }
#else
            case WAKETIMER: {
                MOTORA_PIN = 0;
                if (wakeup_timer_count > 1) {
                    set_wakeup_timer(wakeup_timer_count - 1, 32767);
                } else {
                    sleep_player();
                    WakeTimerDisable();
                }
                break;
            }
#endif
            default: {
                break;
            }
        }
        isr_source = UNKNOWN;
    }
}
