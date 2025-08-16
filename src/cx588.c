#include "cx588.h"
#include "GPIO.h"
#include "delay.h"

#define P_DATA P33
#define data   __xdata

#ifdef STC8Gxx
#if MAIN_Fosc == 24000000L
void Delay400us(void) //@24.000MHz
{
    unsigned char data i, j;

    i = 13;
    j = 117;
    do {
        while (--j);
    } while (--i);
}
void Delay1200us(void) //@24.000MHz
{
    unsigned char data i, j;

    _nop_();
    i = 38;
    j = 100;
    do {
        while (--j);
    } while (--i);
}
#elif MAIN_Fosc == 11059200L
void Delay400us(void) //@11.0592MHz
{
    unsigned char data i, j;

    _nop_();
    i = 6;
    j = 188;
    do {
        while (--j);
    } while (--i);
}
void Delay1200us(void) //@11.0592MHz
{
    unsigned char data i, j;

    _nop_();
    i = 18;
    j = 57;
    do {
        while (--j);
    } while (--i);
}
#endif
#endif // STC8Gxx

/*--------------------------------------
;模块名称:Line_1A_CX588(UC8 SB_DATA)
;功    能:实现一线串口通信函数
;入    参:SB_DATA为发送数据
;出    参:
;P_DATA 为数据口（连接IOA2）
;-------------------------------------*/
void Line_1A_CXN588(UC8 SB_DATA)
{
    UC8 S_DATA;
    __bit B_DATA;

    S_DATA = SB_DATA;
    P_DATA = 0;             // 现将总线拉低
    delay_ms(6);            // 延时 6ms
    B_DATA = S_DATA & 0X01; // 取低位
    for (UC8 j = 0; j < 8; j++) {
        if (B_DATA == 1) {
            P_DATA = 1;
            Delay1200us(); // 延时 1.2ms
            P_DATA = 0;
            Delay400us(); // 延时 400us
        } else {
            P_DATA = 1;
            Delay400us(); // 延时 400us
            P_DATA = 0;
            Delay1200us(); // 延时 1.2ms
        }
        S_DATA = S_DATA >> 1; // 先发送低位，再发送高位
        B_DATA = S_DATA & 0X01;
    }
    P_DATA = 1; // 空闲时将该脚拉高即可
    /*同时注意，芯片初始化的时候，请将信号脚拉高*/
}

/*--------------------------------------
;模块名称:Sleep_CX588()
;功    能:进入睡眠模式
;入    参:
;出    参:
;P_DATA 为数据口（连接IOA2）
;-------------------------------------*/
void Sleep_CX588(void)
{
    Line_1A_CXN588(0xF0);
}

/*--------------------------------------
;模块名称:Wakeup_CX588()
;功    能:唤醒CX588
;入    参:
;出    参:
;P_DATA 为数据口（连接IOA2）
;-------------------------------------*/
void Wakeup_CX588(void)
{
    P_DATA = 0;
    delay_ms(40);
    P_DATA = 1;
}