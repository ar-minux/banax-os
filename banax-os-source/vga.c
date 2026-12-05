/* BANAX - VGA 文本模式驱动实现 */
#include "vga.h"

static uint16_t* VGA_MEM = (uint16_t*)0xB8000;
static size_t vga_row;
static size_t vga_col;
static uint8_t vga_color;

uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
    return fg | bg << 4;
}

static inline uint16_t vga_entry(unsigned char uc, uint8_t color) {
    return (uint16_t)uc | (uint16_t)color << 8;
}

void vga_initialize(void) {
    vga_row = 0;
    vga_col = 0;
    vga_color = vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK);
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_putentryat(' ', vga_color, x, y);
        }
    }
}

void vga_setcolor(uint8_t color) {
    vga_color = color;
}

void vga_putentryat(char c, uint8_t color, size_t x, size_t y) {
    const size_t index = y * VGA_WIDTH + x;
    VGA_MEM[index] = vga_entry(c, color);
}

static void vga_scroll(void) {
    /* 把上面的行往上移一行 */
    for (size_t y = 1; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            uint16_t entry = VGA_MEM[y * VGA_WIDTH + x];
            VGA_MEM[(y-1) * VGA_WIDTH + x] = entry;
        }
    }
    /* 最后一行清空 */
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        vga_putentryat(' ', vga_color, x, VGA_HEIGHT - 1);
    }
    vga_row = VGA_HEIGHT - 1;
}

void vga_putchar(char c) {
    switch (c) {
        case '\n':
            vga_row++;
            vga_col = 0;
            break;
        case '\b':
            if (vga_col > 0) {
                vga_col--;
                vga_putentryat(' ', vga_color, vga_col, vga_row);
            }
            break;
        case '\t':
            vga_col = (vga_col + 8) & ~7;
            break;
        default:
            vga_putentryat(c, vga_color, vga_col, vga_row);
            vga_col++;
            break;
    }

    if (vga_col >= VGA_WIDTH) {
        vga_col = 0;
        vga_row++;
    }

    if (vga_row >= VGA_HEIGHT) {
        vga_scroll();
    }
}

void vga_write(const char* data) {
    for (size_t i = 0; data[i] != '\0'; i++) {
        vga_putchar(data[i]);
    }
}

void vga_writestr(const char* data) {
    vga_write(data);
}

void vga_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            vga_putentryat(' ', vga_color, x, y);
        }
    }
    vga_row = 0;
    vga_col = 0;
}

void vga_move_cursor(size_t x, size_t y) {
    vga_col = x;
    vga_row = y;
}
