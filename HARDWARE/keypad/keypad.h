#ifndef KEYPAD_H
#define KEYPAD_H

void Keypad_Init(void);
/* 每 10 ms 调用，一次按压只返回一个按键字符。0 表示没有事件。 */
char Keypad_Scan(void);

#endif
