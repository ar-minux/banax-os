/* BANAX - 简单内存文件系统 (RAM FS) */
#ifndef RAMFS_H
#define RAMFS_H

#include "vga.h"

#define RAMFS_MAX_FILES  32
#define RAMFS_MAX_FILENAME 32
#define RAMFS_MAX_SIZE   (64 * 1024)  /* 64KB 总空间 */

/* 持久化用的 LBA 起始扇区（硬盘第 100 扇区开始） */
#define RAMFS_DISK_LBA   100

typedef struct {
    char name[RAMFS_MAX_FILENAME];
    uint32_t offset;  /* 在数据区的偏移 */
    uint32_t size;
    int used;
} ramfs_file_t;

void ramfs_init(void);
int ramfs_create(const char* name);
int ramfs_write(const char* name, const uint8_t* data, uint32_t size);
uint8_t* ramfs_read(const char* name, uint32_t* out_size);
int ramfs_delete(const char* name);
void ramfs_list(void);
int ramfs_exists(const char* name);
int ramfs_save_to_disk(void);
int ramfs_load_from_disk(void);

#endif
