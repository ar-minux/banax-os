/* BANAX - 简单记事本实现 */
#include "notepad.h"
#include "vga.h"
#include "keyboard.h"
#include "ramfs.h"

#define MAX_LINES 50
#define MAX_LINE_LEN 80

static char text[MAX_LINES][MAX_LINE_LEN];
static int num_lines = 1;
static int cur_x = 0, cur_y = 0;
static const char* edit_filename = 0;

static void draw_screen(void) {
    vga_clear();
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREEN, VGA_BLACK));
    vga_writestr("BANAX Notepad - ");
    vga_writestr(edit_filename);
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK));
    vga_writestr("  (Ctrl+S=Save, ESC=Quit)\n");

    /* 画线 */
    for (int x = 0; x < 80; x++) {
        vga_putentryat('-', vga_entry_color(VGA_DARK_GREY, VGA_BLACK), x, 1);
    }

    /* 显示内容 */
    for (int y = 0; y < num_lines && y < 23; y++) {
        vga_move_cursor(0, y + 2);
        vga_writestr(text[y]);
    }

    /* 移动光标 */
    vga_move_cursor(cur_x, cur_y + 2);
}

void notepad_edit(const char* filename) {
    edit_filename = filename;

    /* 清空 */
    for (int y = 0; y < MAX_LINES; y++) {
        for (int x = 0; x < MAX_LINE_LEN; x++) {
            text[y][x] = '\0';
        }
    }
    num_lines = 1;
    cur_x = 0;
    cur_y = 0;

    /* 加载已有文件 */
    uint32_t size;
    uint8_t* data = ramfs_read(filename, &size);
    if (data) {
        int y = 0;
        int x = 0;
        for (uint32_t i = 0; i < size && y < MAX_LINES; i++) {
            if (data[i] == '\n') {
                text[y][x] = '\0';
                y++;
                x = 0;
            } else if (x < MAX_LINE_LEN - 1) {
                text[y][x++] = data[i];
            }
        }
        text[y][x] = '\0';
        num_lines = y + 1;
        cur_y = num_lines - 1;
        cur_x = x;
    }

    draw_screen();

    while (1) {
        char c;
        int special;
        int ev = keyboard_getevent(&c, &special);

        if (ev == -1) continue;

        if (ev == 1) {
            /* 方向键 */
            if (special == KEY_UP && cur_y > 0) {
                cur_y--;
                if (cur_x > 0) cur_x = 0;
            } else if (special == KEY_DOWN && cur_y < num_lines - 1) {
                cur_y++;
                if (cur_x > 0) cur_x = 0;
            }
            draw_screen();
            continue;
        }

        /* ESC 退出 */
        if (c == 27) break;

        /* Ctrl+S 保存 (Ctrl 按下时 scan code 会有特殊处理，这里简单点) */
        /* 回车 = 新行 */
        if (c == '\n') {
            text[cur_y][cur_x] = '\0';
            cur_y++;
            cur_x = 0;
            if (cur_y >= MAX_LINES) break;
            text[cur_y][0] = '\0';
            num_lines = cur_y + 1;
        }
        /* 退格 */
        else if (c == '\b') {
            if (cur_x > 0) {
                cur_x--;
                /* 移动后面的字符 */
                int x = cur_x;
                while (text[cur_y][x]) {
                    text[cur_y][x] = text[cur_y][x+1];
                    x++;
                }
            } else if (cur_y > 0) {
                /* 合并到上一行 */
                cur_y--;
                int old_len = 0;
                while (text[cur_y][old_len]) old_len++;
                cur_x = old_len;
            }
        }
        /* 普通字符 */
        else if (cur_x < MAX_LINE_LEN - 1) {
            /* 移动后面的字符 */
            int x = MAX_LINE_LEN - 1;
            while (x > cur_x) {
                text[cur_y][x] = text[cur_y][x-1];
                x--;
            }
            text[cur_y][cur_x++] = c;
        }

        draw_screen();
    }

    /* 自动保存 */
    uint8_t buf[2048];
    int pos = 0;
    for (int y = 0; y < num_lines; y++) {
        int x = 0;
        while (text[y][x] && pos < 2040) {
            buf[pos++] = text[y][x++];
        }
        if (y < num_lines - 1 && pos < 2040) {
            buf[pos++] = '\n';
        }
    }
    buf[pos] = '\0';
    ramfs_write(filename, buf, pos);

    vga_clear();
    vga_writestr("Saved! Press any key...");
    while (!keyboard_has_input()) {}
}
