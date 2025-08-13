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
#include "Exti.h"
#include "cx588.h"

#ifndef __SDCC
#include <lint.h>
#error "This header file must be used for SDCC compiler !"
#endif
#include <compiler.h>

#define MAX_SOUND 14
// #define TEST_PLAY
#define KEY_PIN     P32
#define KEY_PRESSED 0 // 按键按下为低电平

/***************	功能说明	****************

本例程基于STC8H8K64U为主控芯片的实验箱8进行编写测试，STC8G、STC8H系列芯片可通用参考.

下载时, 选择时钟 24MHz (可以在配置文件"config.h"中修改).

******************************************/

/*************	本地变量声明	**************/
u8 WakeUpSource = 0;
u8 PlayIndex = 1;

/*************	本地函数声明	**************/
/**
 * 按键检测
 */
__bit read_key(void)
{
    if (KEY_PIN == KEY_PRESSED) {           // 第一次检测到按下
        delay_ms(15);                       // 延时消抖（10~20ms）
        if (KEY_PIN == KEY_PRESSED) {       // 再次确认
            while (KEY_PIN == KEY_PRESSED); // 等待释放（防止连发）
            return 1;                       // 确认有效按键
        }
    }
    return 0;
}

/**
 * 播放下一首
 */
void play_next(void)
{
    if (PlayIndex > MAX_SOUND) PlayIndex = 1;
    Line_1A_CXN588(PlayIndex);
    PlayIndex++;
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
}

/******************** INT配置函数 **************************/
void Exti_config(void)
{
    EXTI_InitTypeDef Exti_InitStructure;              // 结构定义
    Exti_InitStructure.EXTI_Mode = EXT_MODE_RiseFall; // 中断模式,   EXT_MODE_RiseFall,EXT_MODE_Fall
    Exti_InitStructure.EXTI_Priority = Priority_0;    // 优先级(低到高) Priority_0,Priority_1,Priority_2,Priority_3
    Exti_InitStructure.EXTI_Interrupt = ENABLE;       // 中断使能, ENABLE/DISABLE;
    Ext_Inilize(EXT_INT0, &Exti_InitStructure);       // 初始化
}

/******************** 主函数 **************************/
void main(void)
{
#ifdef TEST_PLAY
    u8 i = 1;
#endif
    GPIO_config();
#ifndef TEST_PLAY
    while (!INT0); // 等待外中断为高电平
    delay_ms(10);  // delay 10ms
    Exti_config();
#endif
    delay_ms(1000);
#ifdef TEST_PLAY
    P33 = 0;
    delay_ms(40);
    P33 = 1;
#endif
    EA = 1; // Enable all interrupt
    while (1) {
#ifdef TEST_PLAY
        P32 = 0;
        delay_ms(100);
        P32 = 1;
        if (i > MAX_SOUND) i = 1;
        Line_1A_CXN588(i);
        i++;
        delay_ms(1000);
#endif
        if (read_key()) {
            play_next();
        }
    }
}
