/* BANAX - 图形系统实现 (Mode 13h: 320x200 256色) */
#include "graphics.h"
#include "keyboard.h"

static unsigned char* vga_gfx = (unsigned char*)0xA0000;

static inline void outb(uint16_t port, uint8_t val) {
    asm volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void gfx_init(void) {
    /* 设置 VGA Mode 13h: 320x200 256色 */
    asm volatile("int $0x10" : : "a"(0x0013));
}

void gfx_textmode(void) {
    /* 切回文本模式 80x25 */
    asm volatile("int $0x10" : : "a"(0x0003));
}

void gfx_putpixel(int x, int y, unsigned char color) {
    if (x < 0 || x >= 320 || y < 0 || y >= 200) return;
    vga_gfx[y * 320 + x] = color;
}

void gfx_draw_rect(int x, int y, int w, int h, unsigned char color) {
    for (int j = 0; j < h; j++) {
        for (int i = 0; i < w; i++) {
            gfx_putpixel(x + i, y + j, color);
        }
    }
}

void gfx_draw_circle(int cx, int cy, int r, unsigned char color) {
    for (int y = -r; y <= r; y++) {
        for (int x = -r; x <= r; x++) {
            if (x*x + y*y <= r*r) {
                gfx_putpixel(cx + x, cy + y, color);
            }
        }
    }
}

void gfx_demo(void) {
    gfx_init();

    /* 清屏 - 深蓝色背景 */
    gfx_draw_rect(0, 0, 320, 200, 1);

    /* 画几个彩色矩形 */
    gfx_draw_rect(20, 20, 80, 60, 14);  /* 黄色 */
    gfx_draw_rect(120, 40, 60, 80, 4);   /* 红色 */
    gfx_draw_rect(200, 60, 100, 50, 2);  /* 绿色 */

    /* 画个圆 */
    gfx_draw_circle(160, 100, 40, 15);   /* 亮白色 */

    /* 画个小太阳 */
    gfx_draw_circle(270, 30, 15, 14);    /* 黄色太阳 */

    /* 等待按键 */
    while (!keyboard_has_input()) {}
    keyboard_getevent((char*)0, (int*)0);  /* 吃掉按键 */

    gfx_textmode();
}
