/* BANAX - 贪吃蛇游戏实现 */
#include "snake.h"
#include "vga.h"
#include "keyboard.h"

#define SNAKE_MAX_LEN  100
#define GAME_WIDTH     40
#define GAME_HEIGHT    20

static int snake_x[SNAKE_MAX_LEN];
static int snake_y[SNAKE_MAX_LEN];
static int snake_len = 3;
static int dir_x = 1, dir_y = 0;
static int food_x, food_y;
static int score = 0;

static void delay(void) {
    /* 简单空循环延时 */
    for (volatile int i = 0; i < 2000000; i++);
}

static void draw_border(void) {
    vga_setcolor(vga_entry_color(VGA_WHITE, VGA_BLACK));
    /* 上下边框 */
    for (int x = 0; x < GAME_WIDTH; x++) {
        vga_putentryat('#', vga_entry_color(VGA_WHITE, VGA_BLACK), x, 0);
        vga_putentryat('#', vga_entry_color(VGA_WHITE, VGA_BLACK), x, GAME_HEIGHT-1);
    }
    /* 左右边框 */
    for (int y = 0; y < GAME_HEIGHT; y++) {
        vga_putentryat('#', vga_entry_color(VGA_WHITE, VGA_BLACK), 0, y);
        vga_putentryat('#', vga_entry_color(VGA_WHITE, VGA_BLACK), GAME_WIDTH-1, y);
    }
}

static void place_food(void) {
    /* 简单随机（用时间当种子，这里随便放） */
    food_x = 5 + (score * 7) % (GAME_WIDTH - 10);
    food_y = 5 + (score * 3) % (GAME_HEIGHT - 10);
}

static void draw_snake(void) {
    for (int i = 0; i < snake_len; i++) {
        vga_putentryat('o', vga_entry_color(VGA_GREEN, VGA_BLACK), snake_x[i], snake_y[i]);
    }
}

static void erase_tail(void) {
    vga_putentryat(' ', vga_entry_color(VGA_WHITE, VGA_BLACK), snake_x[snake_len-1], snake_y[snake_len-1]);
}

static int check_collision(int x, int y) {
    /* 撞墙 */
    if (x <= 0 || x >= GAME_WIDTH-1 || y <= 0 || y >= GAME_HEIGHT-1) return 1;
    /* 撞自己 */
    for (int i = 0; i < snake_len; i++) {
        if (snake_x[i] == x && snake_y[i] == y) return 1;
    }
    return 0;
}

void snake_game(void) {
    vga_clear();

    /* 初始化蛇 */
    snake_len = 3;
    dir_x = 1; dir_y = 0;
    score = 0;
    snake_x[0] = 10; snake_y[0] = 10;
    snake_x[1] = 9; snake_y[1] = 10;
    snake_x[2] = 8; snake_y[2] = 10;
    place_food();

    draw_border();
    vga_putentryat('*', vga_entry_color(VGA_RED, VGA_BLACK), food_x, food_y);

    vga_setcolor(vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK));
    vga_writestr("\nSnake Game! Arrow keys to move. ESC to quit.\n");

    while (1) {
        /* 非阻塞读键盘 */
        if (keyboard_has_input()) {
            char c;
            int special;
            int ev = keyboard_getevent(&c, &special);
            if (ev == 1) {
                if (special == KEY_UP && dir_y != 1) { dir_x = 0; dir_y = -1; }
                else if (special == KEY_DOWN && dir_y != -1) { dir_x = 0; dir_y = 1; }
                else if (special == KEY_LEFT && dir_x != 1) { dir_x = -1; dir_y = 0; }
                else if (special == KEY_RIGHT && dir_x != -1) { dir_x = 1; dir_y = 0; }
            } else if (ev == 0 && c == 27) {
                /* ESC 退出 */
                break;
            }
        }

        /* 移动蛇 */
        int new_x = snake_x[0] + dir_x;
        int new_y = snake_y[0] + dir_y;

        if (check_collision(new_x, new_y)) {
            /* 游戏结束 */
            vga_move_cursor(0, GAME_HEIGHT + 2);
            vga_setcolor(vga_entry_color(VGA_RED, VGA_BLACK));
            vga_writestr("Game Over! Score: ");
            /* 简单打印分数 */
            char buf[12];
            int pos = 11;
            buf[pos--] = '\0';
            int s = score;
            if (s == 0) buf[pos--] = '0';
            while (s > 0) { buf[pos--] = '0' + s%10; s/=10; }
            vga_writestr(&buf[pos+1]);
            vga_writestr("\nPress any key...");
            while (!keyboard_has_input()) {}
            break;
        }

        /* 吃东西 */
        int ate = (new_x == food_x && new_y == food_y);

        /* 移动身体 */
        if (ate) {
            snake_len++;
            score += 10;
        } else {
            erase_tail();
        }

        for (int i = snake_len-1; i > 0; i--) {
            snake_x[i] = snake_x[i-1];
            snake_y[i] = snake_y[i-1];
        }
        snake_x[0] = new_x;
        snake_y[0] = new_y;

        draw_snake();

        if (ate) {
            place_food();
            vga_putentryat('*', vga_entry_color(VGA_RED, VGA_BLACK), food_x, food_y);
        }

        delay();
    }

    vga_clear();
}
