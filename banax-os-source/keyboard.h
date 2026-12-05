/* BANAX - 键盘驱动 */
#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "vga.h"

/* 特殊键码 */
#define KEY_UP      0x48
#define KEY_DOWN    0x50
#define KEY_LEFT    0x4B
#define KEY_RIGHT   0x4D

void keyboard_init(void);
int keyboard_has_input(void);

/* 获取按键事件：
 * 返回 0 = 普通字符，存在 out 里
 * 返回 1 = 特殊键，存在 special 里（KEY_UP 等）
 * 返回 -1 = 无效事件（Shift按下/释放等，忽略）
 */
int keyboard_getevent(char* out, int* special);

#endif
