/* BANAX - PS/2 键盘驱动实现 (v2.0 - 支持方向键和特殊键) */
#include "keyboard.h"
#include "vga.h"

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* 特殊键码定义 */
#define KEY_UP      0x48
#define KEY_DOWN    0x50
#define KEY_LEFT    0x4B
#define KEY_RIGHT   0x4D
#define KEY_TAB     0x0F
#define KEY_ENTER   0x1C
#define KEY_BACKSPACE 0x0E
#define KEY_ESC     0x01
#define KEY_F1      0x3B
#define KEY_F2      0x3C

/* 普通字符扫描码映射表 */
static const char scancode_map[128] = {
    0,   /* 0x00 */
    0,   /* 0x01 ESC */
    '1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
    '-', '=', '\b',
    '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p',
    '[', ']',
    '\n',
    0,   /* LCtrl */
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l',
    ';', '\'', '`',
    0,   /* LShift */
    '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm',
    ',', '.', '/',
    0,   /* RShift */
    '*',
    0,   /* LAlt */
    ' ',
};

static int shift_pressed = 0;
static int extended_key = 0;  /* 0xE0 前缀，扩展键 */

void keyboard_init(void) {
    while (inb(0x64) & 1) {
        inb(0x60);
    }
}

int keyboard_has_input(void) {
    return inb(0x64) & 1;
}

/* 返回按键事件：0=普通字符(存在out)，1=特殊键(存在special) */
int keyboard_getevent(char* out, int* special) {
    while (!keyboard_has_input()) {}

    uint8_t scancode = inb(0x60);

    /* 扩展键前缀 0xE0 */
    if (scancode == 0xE0) {
        extended_key = 1;
        return -1;
    }

    /* 按键释放 */
    if (scancode & 0x80) {
        scancode &= 0x7F;
        if (scancode == 0x2A || scancode == 0x36) {
            shift_pressed = 0;
        }
        extended_key = 0;
        return -1;
    }

    /* Shift 按下 */
    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = 1;
        extended_key = 0;
        return -1;
    }

    /* 扩展键（方向键等） */
    if (extended_key) {
        *special = scancode;
        extended_key = 0;
        return 1;
    }

    /* 特殊键（非扩展） */
    if (scancode == KEY_UP || scancode == KEY_DOWN ||
        scancode == KEY_LEFT || scancode == KEY_RIGHT) {
        *special = scancode;
        return 1;
    }

    if (scancode >= 128) return -1;

    char c = scancode_map[scancode];
    if (c == 0) return -1;

    /* Shift 状态转大写和符号 */
    if (shift_pressed) {
        if (c >= 'a' && c <= 'z') {
            c -= 32;
        } else {
            switch (c) {
                case '1': c = '!'; break;
                case '2': c = '@'; break;
                case '3': c = '#'; break;
                case '4': c = '$'; break;
                case '5': c = '%'; break;
                case '6': c = '^'; break;
                case '7': c = '&'; break;
                case '8': c = '*'; break;
                case '9': c = '('; break;
                case '0': c = ')'; break;
                case '-': c = '_'; break;
                case '=': c = '+'; break;
                case '[': c = '{'; break;
                case ']': c = '}'; break;
                case ';': c = ':'; break;
                case '\'': c = '"'; break;
                case '`': c = '~'; break;
                case '\\': c = '|'; break;
                case ',': c = '<'; break;
                case '.': c = '>'; break;
                case '/': c = '?'; break;
            }
        }
    }

    *out = c;
    return 0;
}
