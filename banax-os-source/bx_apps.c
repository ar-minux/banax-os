/* BANAX - 内置 .bx 示例程序 */
#include "bx_apps.h"
#include "ramfs.h"
#include "vga.h"
#include "snake.h"

static int str_eq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == *b;
}

/* 内置程序：hello */
static void app_hello(void) {
    vga_writestr("\n");
    vga_writestr("  Hello World!\n");
    vga_writestr("  This is a .bx program running on BANAX.\n");
    vga_writestr("  Welcome to the New World!\n\n");
}

/* 内置程序：calc */
static void app_calc(void) {
    vga_writestr("\n  Simple Calculator\n");
    vga_writestr("  -----------------\n");
    vga_writestr("  1 + 1 = 2\n");
    vga_writestr("  2 * 3 = 6\n");
    vga_writestr("  10 / 2 = 5\n");
    vga_writestr("  (More features coming soon!)\n\n");
}

/* 内置程序：about */
static void app_about(void) {
    vga_writestr("\n");
    vga_writestr("  BANAX Application Ecosystem\n");
    vga_writestr("  ---------------------------\n");
    vga_writestr("  Built-in apps:\n");
    vga_writestr("    hello.bx  - Hello World\n");
    vga_writestr("    calc.bx   - Calculator\n");
    vga_writestr("    about.bx  - This screen\n");
    vga_writestr("    game.bx   - Snake game\n\n");
}

/* 把内置程序写入 BanaxFS */
void bx_apps_init(void) {
    /* hello.bx */
    ramfs_write("hello.bx", (const uint8_t*)"BANAX Hello App v1.0", 21);
    ramfs_write("calc.bx", (const uint8_t*)"BANAX Calculator v1.0", 23);
    ramfs_write("about.bx", (const uint8_t*)"BANAX About v1.0", 17);
    ramfs_write("game.bx", (const uint8_t*)"BANAX Snake Game", 17);
}

/* 运行内置程序 */
int bx_apps_run(const char* name) {
    if (str_eq(name, "hello.bx") || str_eq(name, "hello")) {
        app_hello();
        return 0;
    } else if (str_eq(name, "calc.bx") || str_eq(name, "calc")) {
        app_calc();
        return 0;
    } else if (str_eq(name, "about.bx") || str_eq(name, "about")) {
        app_about();
        return 0;
    } else if (str_eq(name, "game.bx") || str_eq(name, "game")) {
        snake_game();
        return 0;
    }
    return -1;
}
