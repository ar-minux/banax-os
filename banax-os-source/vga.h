/* BANAX - VGA 文本模式驱动 */
#ifndef VGA_H
#define VGA_H

/* 自定义类型 (freestanding 环境) */
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned int size_t;

#define VGA_WIDTH   80
#define VGA_HEIGHT  25

/* VGA 颜色枚举 */
enum vga_color {
    VGA_BLACK = 0,
    VGA_BLUE = 1,
    VGA_GREEN = 2,
    VGA_CYAN = 3,
    VGA_RED = 4,
    VGA_MAGENTA = 5,
    VGA_BROWN = 6,
    VGA_LIGHT_GREY = 7,
    VGA_DARK_GREY = 8,
    VGA_LIGHT_BLUE = 9,
    VGA_LIGHT_GREEN = 10,
    VGA_LIGHT_CYAN = 11,
    VGA_LIGHT_RED = 12,
    VGA_LIGHT_MAGENTA = 13,
    VGA_YELLOW = 14,
    VGA_WHITE = 15,
};

void vga_initialize(void);
void vga_setcolor(uint8_t color);
uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg);
void vga_putentryat(char c, uint8_t color, size_t x, size_t y);
void vga_putchar(char c);
void vga_write(const char* data);
void vga_writestr(const char* data);
void vga_clear(void);
void vga_move_cursor(size_t x, size_t y);

#endif
