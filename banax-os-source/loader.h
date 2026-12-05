/* BANAX - .bx 程序加载器 */
#ifndef LOADER_H
#define LOADER_H

#include "vga.h"

/* .bx 文件魔数: "BX01" */
#define BX_MAGIC0  'B'
#define BX_MAGIC1  'X'
#define BX_MAGIC2  '0'
#define BX_MAGIC3  '1'

/* .bx 文件头结构 (16 字节) */
typedef struct {
    uint8_t magic[4];      /* "BX01" */
    uint32_t entry;        /* 入口点偏移 */
    uint32_t code_size;    /* 代码段大小 */
    uint32_t data_size;    /* 数据段大小 */
} bx_header_t;

/* 系统调用号 */
#define SYS_PRINT_STRING  1
#define SYS_PRINT_CHAR    2
#define SYS_EXIT          3

int loader_run(const char* filename);

#endif
