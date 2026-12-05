/* BANAX - .bx 程序加载器实现 */
#include "loader.h"
#include "ramfs.h"
#include "vga.h"
#include "bx_apps.h"

/* 程序运行的内存区域 (1MB 开始) */
static uint8_t* prog_mem = (uint8_t*)0x100000;  /* 1MB 处 */

/* 系统调用处理 */
static void syscall_handler(int num, int arg1, int arg2) {
    switch (num) {
        case SYS_PRINT_STRING:
            vga_writestr((const char*)arg1);
            break;
        case SYS_PRINT_CHAR:
            vga_putchar(arg1);
            break;
        case SYS_EXIT:
            vga_writestr("\n[Program exited]\n\n");
            break;
    }
}

int loader_run(const char* filename) {
    /* 先检查是不是内置程序 */
    if (bx_apps_run(filename) == 0) {
        return 0;
    }

    /* 然后尝试从文件系统加载 */
    uint32_t size;
    uint8_t* data = ramfs_read(filename, &size);
    if (!data) {
        vga_writestr("\nError: program not found: ");
        vga_writestr(filename);
        vga_writestr("\nBuilt-in apps: hello, calc, about, game\n\n");
        return -1;
    }

    /* 检查魔数 */
    bx_header_t* hdr = (bx_header_t*)data;
    if (hdr->magic[0] != BX_MAGIC0 ||
        hdr->magic[1] != BX_MAGIC1 ||
        hdr->magic[2] != BX_MAGIC2 ||
        hdr->magic[3] != BX_MAGIC3) {
        vga_writestr("\nError: not a valid .bx file\n");
        return -1;
    }

    vga_writestr("\nLoading program: ");
    vga_writestr(filename);
    vga_putchar('\n');

    /* 复制代码段到程序内存 */
    uint8_t* code_start = (uint8_t*)(data + sizeof(bx_header_t));
    for (uint32_t i = 0; i < hdr->code_size; i++) {
        prog_mem[i] = code_start[i];
    }

    /* 复制数据段 */
    uint8_t* data_start = code_start + hdr->code_size;
    for (uint32_t i = 0; i < hdr->data_size; i++) {
        prog_mem[hdr->code_size + i] = data_start[i];
    }

    vga_writestr("Running...\n\n");

    /* 跳转到入口点执行 */
    void (*entry)(void) = (void(*)(void))(prog_mem + hdr->entry);
    entry();

    return 0;
}
