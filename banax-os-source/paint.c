/* BANAX - 画图板实现 */
#include "paint.h"
#include "vga.h"
#include "keyboard.h"

#define CURSOR_CHAR  '@'

void paint_program(void) {
    vga_clear();

    int cur_x = 40;
    int cur_y = 12;
    int color = VGA_WHITE;
    int drawing = 1;  /* 按住就画 */

    vga_setcolor(vga_entry_color(VGA_LIGHT_GREEN, VGA_BLACK));
    vga_writestr("=== BANAX Paint ===");
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK));
    vga_move_cursor(0, 1);
    vga_writestr("Arrows=Move  Space=Draw  C=Clear  Q=Quit");

    /* 画光标 */
    vga_putentryat(CURSOR_CHAR, vga_entry_color(VGA_YELLOW, VGA_BLACK), cur_x, cur_y);

    vga_move_cursor(0, 24);
    vga_writestr("Pos: ");

    while (1) {
        char c;
        int special;
        int ev = keyboard_getevent(&c, &special);

        if (ev == 1) {
            /* 方向键移动 */
            int new_x = cur_x;
            int new_y = cur_y;

            if (special == KEY_UP) new_y--;
            else if (special == KEY_DOWN) new_y++;
            else if (special == KEY_LEFT) new_x--;
            else if (special == KEY_RIGHT) new_x++;

            /* 边界检查 */
            if (new_x < 0 || new_x >= VGA_WIDTH) continue;
            if (new_y < 3 || new_y >= VGA_HEIGHT - 2) continue;

            /* 擦掉旧光标 */
            vga_putentryat(' ', vga_entry_color(VGA_BLACK, VGA_BLACK), cur_x, cur_y);

            cur_x = new_x;
            cur_y = new_y;

            /* 画新光标 */
            vga_putentryat(CURSOR_CHAR, vga_entry_color(VGA_YELLOW, VGA_BLACK), cur_x, cur_y);

            /* 更新位置显示 */
            vga_move_cursor(5, 24);
            char buf[8];
            int p = 7;
            buf[p--] = '\0';
            int x = cur_x;
            while (x > 0) { buf[p--] = '0' + x%10; x/=10; }
            vga_writestr(&buf[p+1]);
            vga_writestr(",");
            p = 7;
            buf[p--] = '\0';
            int y = cur_y;
            while (y > 0) { buf[p--] = '0' + y%10; y/=10; }
            vga_writestr(&buf[p+1]);

        } else if (ev == 0) {
            /* 普通按键 */
            if (c == 'q' || c == 'Q') {
                break;
            } else if (c == ' ') {
                /* 画点 */
                vga_putentryat('*', vga_entry_color(color, VGA_BLACK), cur_x, cur_y);
            } else if (c == 'c' || c == 'C') {
                /* 清屏 */
                for (int y = 3; y < VGA_HEIGHT - 1; y++) {
                    for (int x = 0; x < VGA_WIDTH; x++) {
                        vga_putentryat(' ', vga_entry_color(VGA_BLACK, VGA_BLACK), x, y);
                    }
                }
            } else if (c >= '1' && c <= '7') {
                /* 换颜色 */
                color = c - '0';
            }
        }
    }

    vga_clear();
}
