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

/******************	定义版硬件本号	****************/
#define BOARD_VER 2

/******************	定义运行参数	****************/
#define MUSIC_COUNT  17
#define MCU_SLEEP_MS 500

/******************	定义按键引脚	****************/
#define BTN_PIN    P32
#define MOTORA_PIN P54
#if BOARD_VER == 1
#error "Unsupported BOARD_VER 1"
#elif BOARD_VER == 2
#warning "Build for BOARD_VER 2"
#define BUSY_PIN P55
#else
#error "Unsupported BOARD_VER"
#endif

/***************	功能说明	****************

本例程基于STC8H8K64U为主控芯片的实验箱8进行编写测试，STC8G、STC8H系列芯片可通用参考.

下载时, 选择时钟 24MHz (可以在配置文件"config.h"中修改).

******************************************/

/*************	本地变量声明	**************/
volatile u8 isr_source = 0xFF;
u8 status = 0;
u8 play_index = 1;

enum ISR_SOURCE {
    ISR_UNKNOWN,
    ISR_BUTTON,
    ISR_CX588,
    ISR_TIMER,
};

enum Status {
    STA_INIT,
    STA_SLEEP,
    STA_WAKEUP,
    STA_PLAY_START,
    STA_PLAYING,
    STA_PLAY_STOP,
};

/*************	本地函数声明	**************/

/**
 * 唤醒CX588
 */
void music_wakeup(void)
{
    Wakeup_CX588();
}

/**
 * 休眠CX588
 */
void music_sleep(void)
{
    Sleep_CX588();
}

/**
 * 播放当前歌曲
 */
void music_play(void)
{
    Line_1A_CXN588(play_index);
}

/**
 * 选择下一首
 */
void music_next(void)
{
    play_index++;
    if (play_index > MUSIC_COUNT) play_index = 1;
}

/**
 * MCU 休眠指定时间，后面应该执行 MCU_POWER_DOWN();
 */
void mcu_sleep_ms(u16 ms)
{
    isr_source = ISR_TIMER;
    WakeTimerSet(2 * ms - 1);
}

void start_motor(void)
{
    CCAP2L = 0x80;
    CCAP2H = 0x80;
    PWM2_NORMAL();
    Timer0_Run();
}

void stop_motor(void)
{
    Timer0_Stop();
    PWM2_OUT_0();
}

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

    GPIO_InitTypeDef GPIO_MotorA;        // 结构定义
    GPIO_MotorA.Pin = GPIO_Pin_4;        // 指定要初始化的IO,
    GPIO_MotorA.Mode = GPIO_OUT_PP;      // 指定IO的输入或输出方式
    GPIO_Inilize(GPIO_P5, &GPIO_MotorA); // 初始化
    stop_motor();

    GPIO_InitTypeDef GPIO_Busy;        // 结构定义
    GPIO_Busy.Pin = GPIO_Pin_5;        // 指定要初始化的IO,
    GPIO_Busy.Mode = GPIO_PullUp;      // 指定IO的输入或输出方式
    GPIO_Inilize(GPIO_P5, &GPIO_Busy); // 初始化
}

/******************** PCA配置 ********************/
void Timer0_config(void)
{
    Timer0_12T();
    Timer0_AsTimer();
    Timer0_16bitAutoReload();
    T0_Load(0xFB50); // 11.0592Mhz/12T/0x4B0 = 768Hz :: 0-0x4B0 = 0xFB50
    TF0 = 0;
    Timer0_InterruptEnable();
}

/******************** PCA配置 ********************/
void PCA_config(void)
{
    CR = 0;
    CL = 0;
    CH = 0;
    PCA_CLK_T0();
    PCA2_PWM(0); // 768Hz/256 = 3Hz
    CR = 1;
}

/******************** 中断配置函数 **************************/
void Ext_Init(void)
{
    INT0_Fall();
    INT0_Enable();
    INT3_Enable();
}

/******************** 中断服务函数 **************************/
void INT0_Isr(void) __interrupt INT0_VECTOR
{
    INT0_Disable();
    delay_ms(10);
    if (BTN_PIN == 0) {
        isr_source = ISR_BUTTON;
        while (BTN_PIN == 0);
        delay_ms(10);
    }
    INT0_Enable();
}

void INT3_Isr(void) __interrupt INT3_VECTOR
{
    isr_source = ISR_CX588;
}

/******************** 主函数 **************************/
void main(void)
{
    GPIO_config();
    Ext_Init();
    Timer0_config();
    PCA_config();
    EA = 1; // Enable all interrupt
    while (1) {
        switch (status) {
            case STA_INIT: {
                isr_source = ISR_UNKNOWN;
                status = STA_SLEEP;
                stop_motor();
                music_sleep();
                MCU_POWER_DOWN();
                break;
            }
            case STA_SLEEP: {
                switch (isr_source) {
                    case ISR_BUTTON: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_WAKEUP;
                        music_wakeup();
                        if (isr_source == ISR_CX588) {
                            continue;
                        }
                        break;
                    }
                    default: {
                        isr_source = ISR_UNKNOWN;
                        break;
                    }
                }
                MCU_POWER_DOWN();
                break;
            }
            case STA_WAKEUP: {
                switch (isr_source) {
                    case ISR_BUTTON: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_PLAY_STOP;
                        continue;
                        break;
                    }
                    case ISR_CX588: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_PLAY_START;
                        music_play();
                        break;
                    }
                    default: {
                        isr_source = ISR_UNKNOWN;
                        break;
                    }
                }
                MCU_POWER_DOWN();
                break;
            }
            case STA_PLAY_START: {
                switch (isr_source) {
                    case ISR_BUTTON: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_PLAY_STOP;
                        continue;
                        break;
                    }
                    case ISR_CX588: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_PLAYING;
                        start_motor();
                        mcu_sleep_ms(MCU_SLEEP_MS);
                        break;
                    }
                    default: {
                        isr_source = ISR_UNKNOWN;
                        break;
                    }
                }
                MCU_IDLE();
                break;
            }
            case STA_PLAYING: {
                switch (isr_source) {
                    case ISR_BUTTON: {
                        isr_source = ISR_UNKNOWN;
                        music_next();
                        status = STA_PLAY_STOP;
                        continue;
                        break;
                    }
                    case ISR_CX588: {
                        isr_source = ISR_UNKNOWN;
                        status = STA_PLAY_STOP;
                        continue;
                        break;
                    }
                    case ISR_TIMER: {
                        isr_source = ISR_UNKNOWN;
                        if (BUSY_PIN == 1) {
                            status = STA_PLAY_STOP;
                            continue;
                        }
                        break;
                    }
                    default: {
                        isr_source = ISR_UNKNOWN;
                        break;
                    }
                }
                if (status == STA_PLAYING) {
                    mcu_sleep_ms(MCU_SLEEP_MS);
                }
                MCU_IDLE();
                break;
            }
            case STA_PLAY_STOP: {
                isr_source = ISR_UNKNOWN;
                status = STA_SLEEP;
                stop_motor();
                music_sleep();
                MCU_POWER_DOWN();
                break;
            }
            default: {
                isr_source = ISR_UNKNOWN;
                status = STA_INIT;
                MCU_POWER_DOWN();
                break;
            }
        }
        WakeTimerDisable();
        delay_ms(1);
    }
}