#ifndef __INTRINS_H__
#define __INTRINS_H__

#define _nop_() __asm NOP __endasm
extern void bit_testbit_(__bit);
extern unsigned char _cror_(unsigned char,unsigned char);
extern unsigned int _iror_(unsigned int,unsigned char);
extern unsigned long _Iror_(unsigned long,unsigned char);
extern unsigned char _crol_(unsigned char,unsigned char);
extern unsigned int _irol_(unsigned int,unsigned char);
extern unsigned long _Irol_(unsigned long,unsigned char);
extern unsigned char _chkfloat_(float);

#endif