/* BANAX - DOS 风格 Shell v3.0 (游戏+图形+文件系统) */
#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "ramfs.h"
#include "snake.h"
#include "graphics.h"
#include "notepad.h"
#include "loader.h"

#define MAX_CMD_LEN  128
#define HISTORY_SIZE 20

static char cmd_buffer[MAX_CMD_LEN];
static int cmd_pos = 0;

static char history[HISTORY_SIZE][MAX_CMD_LEN];
static int history_count = 0;
static int history_nav_pos = -1;  /* -1 = 没在翻历史 */

static int str_eq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int str_starts_with(const char* s, const char* prefix) {
    while (*prefix) {
        if (*s != *prefix) return 0;
        s++; prefix++;
    }
    return 1;
}

static int str_len(const char* s) {
    int i = 0;
    while (s[i]) i++;
    return i;
}

static void str_copy(char* dst, const char* src) {
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void print_prompt(void) {
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREEN, VGA_BLACK));
    vga_writestr("BANAX ");
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK));
    vga_writestr("> ");
}

static void add_to_history(const char* cmd) {
    if (history_count < HISTORY_SIZE) {
        str_copy(history[history_count], cmd);
        history_count++;
    } else {
        for (int i = 0; i < HISTORY_SIZE - 1; i++) {
            str_copy(history[i], history[i+1]);
        }
        str_copy(history[HISTORY_SIZE-1], cmd);
    }
    history_nav_pos = -1;
}

/* 打印字符串 */
static void cmd_help(void) {
    vga_writestr("\n=== BANAX Commands ===\n\n");
    vga_writestr("  help        Show this help\n");
    vga_writestr("  version     Show version\n");
    vga_writestr("  about       About BANAX\n");
    vga_writestr("  echo TEXT   Print text\n");
    vga_writestr("  clear       Clear screen\n");
    vga_writestr("  ls          List files (BanaxFS)\n");
    vga_writestr("  cat FILE    Show file contents\n");
    vga_writestr("  echo > FILE Write text to file\n");
    vga_writestr("  rm FILE     Delete file\n");
    vga_writestr("  save        Save files to hard disk\n");
    vga_writestr("  load        Load files from hard disk\n");
    vga_writestr("  run PROG    Run a .bx program\n");
    vga_writestr("  heap        Show memory info\n");
    vga_writestr("  history     Show command history\n");
    vga_writestr("  reboot      Reboot computer\n");
    vga_writestr("\n=== Games ===\n");
    vga_writestr("  snake       Play Snake game\n");
    vga_writestr("  notepad F   Open Notepad editor\n");
    vga_writestr("  gfxdemo     Graphics demo\n\n");
}

static void cmd_version(void) {
    vga_writestr("\n=================================\n");
    vga_writestr("  BANAX OS v1.0.0 (Stable Release)\n");
    vga_writestr("  Codename: Spring\n");
    vga_writestr("  Build: 2026-10-26\n");
    vga_writestr("  Kernel: 1.0.0-release\n");
    vga_writestr("=================================\n\n");
}

static void cmd_about(void) {
    vga_writestr("\n");
    vga_writestr("  BANAX Operating System v0.5.0\n");
    vga_writestr("  ----------------------------\n");
    vga_writestr("  A hobby OS built from scratch.\n");
    vga_writestr("  Features:\n");
    vga_writestr("    - DOS-style command line\n");
    vga_writestr("    - BanaxFS file system (64KB RAM disk)\n");
    vga_writestr("    - Command history with arrow keys\n");
    vga_writestr("    - Tab completion\n\n");
}

static void cmd_ls(void) {
    vga_writestr("\nBanaxFS:\n");
    ramfs_list();
    vga_putchar('\n');
}

static void cmd_cat(const char* filename) {
    uint32_t size;
    uint8_t* data = ramfs_read(filename, &size);
    if (!data) {
        vga_writestr("\ncat: ");
        vga_writestr(filename);
        vga_writestr(": file not found\n\n");
        return;
    }
    vga_putchar('\n');
    for (uint32_t i = 0; i < size; i++) {
        vga_putchar(data[i]);
    }
    vga_putchar('\n');
}

static void cmd_rm(const char* filename) {
    if (ramfs_delete(filename) == 0) {
        vga_writestr("\nDeleted: ");
        vga_writestr(filename);
        vga_putchar('\n');
    } else {
        vga_writestr("\nrm: cannot remove '");
        vga_writestr(filename);
        vga_writestr("': no such file\n");
    }
    vga_putchar('\n');
}

static void cmd_echo(const char* args) {
    /* 检查是不是 echo "text" > file.txt */
    const char* redirect = 0;
    const char* p = args;
    while (*p) {
        if (*p == '>' && p > args && *(p-1) == ' ') {
            redirect = p;
            break;
        }
        p++;
    }

    if (redirect) {
        /* 写文件 */
        /* 文本部分 */
        int text_len = redirect - args;
        while (text_len > 0 && args[text_len-1] == ' ') text_len--;

        /* 文件名部分 */
        const char* fname = redirect + 1;
        while (*fname == ' ') fname++;

        ramfs_write(fname, (const uint8_t*)args, text_len);
        vga_writestr("\nWritten to: ");
        vga_writestr(fname);
        vga_writestr(" (");
        /* 简单数字 */
        char buf[12];
        int pos = 11;
        buf[pos--] = '\0';
        int s = text_len;
        if (s == 0) buf[pos--] = '0';
        while (s > 0) { buf[pos--] = '0' + s%10; s/=10; }
        vga_writestr(&buf[pos+1]);
        vga_writestr(" bytes)\n\n");
    } else {
        /* 普通 echo */
        vga_putchar('\n');
        vga_writestr(args);
        vga_putchar('\n');
    }
}

static void cmd_heap(void) {
    vga_writestr("\n=== Memory Info ===\n");
    vga_writestr("  Kernel:    ~19 KB\n");
    vga_writestr("  BanaxFS:   64 KB total\n");
    vga_writestr("  Free:      ~63 KB\n\n");
}

static void cmd_history(void) {
    vga_writestr("\n=== Command History ===\n");
    for (int i = 0; i < history_count; i++) {
        vga_putchar(' ');
        /* 打印序号 */
        char num[4];
        int n = i + 1;
        int pos = 3;
        num[pos--] = '\0';
        while (n > 0) { num[pos--] = '0' + n%10; n/=10; }
        vga_writestr(&num[pos+1]);
        vga_writestr("  ");
        vga_writestr(history[i]);
        vga_putchar('\n');
    }
    vga_putchar('\n');
}

static void cmd_reboot(void) {
    vga_writestr("\nRebooting BANAX...\n");
    uint8_t out = 0xFE;
    asm volatile("outb %0, %1" : : "a"(out), "Nd"(0x64));
}

static void execute_command(const char* cmd) {
    if (cmd[0] == '\0') return;
    add_to_history(cmd);

    if (str_eq(cmd, "help") || str_eq(cmd, "?")) {
        cmd_help();
    } else if (str_eq(cmd, "version") || str_eq(cmd, "ver")) {
        cmd_version();
    } else if (str_eq(cmd, "about")) {
        cmd_about();
    } else if (str_starts_with(cmd, "echo ")) {
        cmd_echo(cmd + 5);
    } else if (str_eq(cmd, "clear") || str_eq(cmd, "cls")) {
        vga_clear();
    } else if (str_eq(cmd, "ls") || str_eq(cmd, "dir")) {
        cmd_ls();
    } else if (str_starts_with(cmd, "cat ")) {
        cmd_cat(cmd + 4);
    } else if (str_starts_with(cmd, "rm ")) {
        cmd_rm(cmd + 3);
    } else if (str_eq(cmd, "save")) {
        if (ramfs_save_to_disk() == 0) {
            vga_writestr("\nSaved to disk!\n\n");
        } else {
            vga_writestr("\nSave failed: no hard disk found\n\n");
        }
    } else if (str_eq(cmd, "load")) {
        if (ramfs_load_from_disk() == 0) {
            vga_writestr("\nLoaded from disk!\n\n");
        } else {
            vga_writestr("\nLoad failed: no saved data\n\n");
        }
    } else if (str_eq(cmd, "heap") || str_eq(cmd, "mem")) {
        cmd_heap();
    } else if (str_eq(cmd, "history") || str_eq(cmd, "hist")) {
        cmd_history();
    } else if (str_eq(cmd, "reboot") || str_eq(cmd, "restart")) {
        cmd_reboot();
    } else if (str_eq(cmd, "snake") || str_eq(cmd, "game")) {
        snake_game();
    } else if (str_starts_with(cmd, "notepad ")) {
        notepad_edit(cmd + 8);
    } else if (str_starts_with(cmd, "run ")) {
        loader_run(cmd + 4);
    } else if (str_eq(cmd, "gfxdemo") || str_eq(cmd, "gfx")) {
        gfx_demo();
    } else {
        vga_writestr("\nUnknown command: ");
        vga_writestr(cmd);
        vga_writestr("\nType 'help' for commands.\n\n");
    }
}

/* Tab 补全 */
static void tab_complete(void) {
    /* 列出所有命令前缀匹配的 */
    /* 简单实现：如果输入的是命令的开头，补全 */
    const char* commands[] = {
        "help", "version", "about", "echo", "clear",
        "ls", "cat", "rm", "heap", "history", "reboot",
        0
    };

    int matches = 0;
    const char* match = 0;

    for (int i = 0; commands[i]; i++) {
        if (str_starts_with(commands[i], cmd_buffer)) {
            matches++;
            match = commands[i];
        }
    }

    if (matches == 1 && match) {
        /* 唯一匹配，补全 */
        while (*match) {
            cmd_buffer[cmd_pos++] = *match;
            vga_putchar(*match);
            match++;
        }
    } else if (matches > 1) {
        /* 多个匹配，显示所有选项 */
        vga_putchar('\n');
        for (int i = 0; commands[i]; i++) {
            if (str_starts_with(commands[i], cmd_buffer)) {
                vga_writestr(commands[i]);
                vga_putchar(' ');
            }
        }
        vga_putchar('\n');
        print_prompt();
        vga_writestr(cmd_buffer);
    }
}

void shell_run(void) {
    vga_clear();
    ramfs_init();

    /* 启动横幅 */
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREEN, VGA_BLACK));
    vga_writestr("  ____              _    __\n");
    vga_writestr(" | __ )  __ _ _ __ | |  /  \\\n");
    vga_writestr(" |  _ \\ / _` | '__|| | / / /\n");
    vga_writestr(" | |_) | (_| | |   | |/ / /__\n");
    vga_writestr(" |____/ \\__,_|_|   |_/_/____/\n");
    vga_setcolor(vga_entry_color(VGA_LIGHT_GREY, VGA_BLACK));
    vga_writestr("\n  Banax OS v1.0.0 Stable Release\n");
    vga_writestr("  Codename: Spring\n");
    vga_writestr("  Type 'help' for commands.\n\n");

    while (1) {
        print_prompt();
        cmd_pos = 0;
        cmd_buffer[0] = '\0';
        history_nav_pos = -1;

        while (1) {
            char c;
            int special;
            int ev = keyboard_getevent(&c, &special);

            if (ev == -1) continue;

            if (ev == 1) {
                /* 特殊键 */
                if (special == KEY_UP) {
                    /* 上箭头：历史上翻 */
                    if (history_count > 0) {
                        if (history_nav_pos == -1) {
                            history_nav_pos = history_count - 1;
                        } else if (history_nav_pos > 0) {
                            history_nav_pos--;
                        }
                        /* 清掉当前行 */
                        for (int i = 0; i < cmd_pos; i++) {
                            vga_putchar('\b');
                        }
                        for (int i = 0; i < cmd_pos; i++) {
                            vga_putchar(' ');
                        }
                        for (int i = 0; i < cmd_pos; i++) {
                            vga_putchar('\b');
                        }
                        /* 显示历史命令 */
                        str_copy(cmd_buffer, history[history_nav_pos]);
                        cmd_pos = str_len(cmd_buffer);
                        vga_writestr(cmd_buffer);
                    }
                } else if (special == KEY_DOWN) {
                    /* 下箭头：历史下翻 */
                    if (history_nav_pos != -1) {
                        history_nav_pos++;
                        if (history_nav_pos >= history_count) {
                            history_nav_pos = -1;
                            cmd_buffer[0] = '\0';
                            cmd_pos = 0;
                        } else {
                            str_copy(cmd_buffer, history[history_nav_pos]);
                            cmd_pos = str_len(cmd_buffer);
                        }
                        /* 重绘行 */
                        for (int i = 0; i < cmd_pos; i++) vga_putchar('\b');
                        for (int i = 0; i < cmd_pos; i++) vga_putchar(' ');
                        for (int i = 0; i < cmd_pos; i++) vga_putchar('\b');
                        vga_writestr(cmd_buffer);
                    }
                }
                continue;
            }

            /* 普通字符 */
            if (c == '\n') {
                vga_putchar('\n');
                cmd_buffer[cmd_pos] = '\0';
                execute_command(cmd_buffer);
                break;
            } else if (c == '\b') {
                if (cmd_pos > 0) {
                    cmd_pos--;
                    vga_putchar('\b');
                }
            } else if (c == '\t') {
                /* Tab 补全 */
                tab_complete();
            } else if (cmd_pos < MAX_CMD_LEN - 1) {
                cmd_buffer[cmd_pos++] = c;
                vga_putchar(c);
            }
        }
    }
}
