/* BANAX - 简单内存文件系统实现 (支持持久化到硬盘) */
#include "ramfs.h"
#include "ata.h"

static ramfs_file_t files[RAMFS_MAX_FILES];
static uint8_t ramfs_data[RAMFS_MAX_SIZE];
static uint32_t ramfs_used = 0;

/* 魔数，用来标识这是 BANAX 文件系统 */
#define RAMFS_MAGIC 0xB16A0001

static int str_eq(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == *b;
}

static int str_copy(char* dst, const char* src, int maxlen) {
    int i = 0;
    while (*src && i < maxlen-1) {
        dst[i++] = *src++;
    }
    dst[i] = '\0';
    return i;
}

void ramfs_init(void) {
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        files[i].used = 0;
        files[i].size = 0;
        files[i].offset = 0;
    }
    ramfs_used = 0;
}

int ramfs_exists(const char* name) {
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (files[i].used && str_eq(files[i].name, name)) {
            return 1;
        }
    }
    return 0;
}

int ramfs_create(const char* name) {
    if (ramfs_exists(name)) return -1;

    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (!files[i].used) {
            str_copy(files[i].name, name, RAMFS_MAX_FILENAME);
            files[i].used = 1;
            files[i].size = 0;
            files[i].offset = 0;
            return 0;
        }
    }
    return -1;
}

int ramfs_write(const char* name, const uint8_t* data, uint32_t size) {
    int idx = -1;
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (files[i].used && str_eq(files[i].name, name)) {
            idx = i;
            break;
        }
    }

    if (idx == -1) {
        if (ramfs_create(name) != 0) return -1;
        for (int i = 0; i < RAMFS_MAX_FILES; i++) {
            if (files[i].used && str_eq(files[i].name, name)) {
                idx = i;
                break;
            }
        }
    }

    /* 简化：直接追加到末尾，不真正释放旧空间 */
    if (ramfs_used + size > RAMFS_MAX_SIZE) return -1;

    files[idx].offset = ramfs_used;
    for (uint32_t i = 0; i < size; i++) {
        ramfs_data[ramfs_used + i] = data[i];
    }
    ramfs_used += size;
    files[idx].size = size;

    return 0;
}

uint8_t* ramfs_read(const char* name, uint32_t* out_size) {
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (files[i].used && str_eq(files[i].name, name)) {
            *out_size = files[i].size;
            return ramfs_data + files[i].offset;
        }
    }
    return 0;
}

int ramfs_delete(const char* name) {
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (files[i].used && str_eq(files[i].name, name)) {
            files[i].used = 0;
            files[i].size = 0;
            return 0;
        }
    }
    return -1;
}

void ramfs_list(void) {
    int count = 0;
    for (int i = 0; i < RAMFS_MAX_FILES; i++) {
        if (files[i].used) {
            vga_writestr("  ");
            vga_writestr(files[i].name);
            int len = 0;
            const char* p = files[i].name;
            while (*p) { len++; p++; }
            for (int j = len; j < 20; j++) {
                vga_putchar(' ');
            }
            uint32_t s = files[i].size;
            char buf[12];
            int pos = 11;
            buf[pos--] = '\0';
            if (s == 0) buf[pos--] = '0';
            while (s > 0) { buf[pos--] = '0' + (s % 10); s /= 10; }
            vga_writestr(&buf[pos+1]);
            vga_writestr(" bytes\n");
            count++;
        }
    }
    if (count == 0) {
        vga_writestr("  (empty)\n");
    }
}

/* 保存整个文件系统到硬盘 */
int ramfs_save_to_disk(void) {
    uint8_t sector[512];

    /* 第一个扇区：文件系统头 */
    uint32_t magic = RAMFS_MAGIC;
    sector[0] = magic & 0xFF;
    sector[1] = (magic >> 8) & 0xFF;
    sector[2] = (magic >> 16) & 0xFF;
    sector[3] = (magic >> 24) & 0xFF;

    /* 文件数量 */
    sector[4] = ramfs_used & 0xFF;
    sector[5] = (ramfs_used >> 8) & 0xFF;

    /* 清空剩下的 */
    for (int i = 6; i < 512; i++) sector[i] = 0;

    /* 写第一个扇区 */
    if (ata_write_sector(RAMFS_DISK_LBA, sector) != 0) return -1;

    /* 写文件数据（简化：直接写整个数据区） */
    /* 64KB = 128 个扇区 */
    for (int s = 0; s < 128; s++) {
        uint32_t offset = s * 512;
        if (offset >= ramfs_used) break;
        ata_write_sector(RAMFS_DISK_LBA + 1 + s, ramfs_data + offset);
    }

    return 0;
}

/* 从硬盘加载文件系统 */
int ramfs_load_from_disk(void) {
    uint8_t sector[512];

    if (ata_read_sector(RAMFS_DISK_LBA, sector) != 0) return -1;

    /* 检查魔数 */
    uint32_t magic = sector[0] | (sector[1] << 8) | (sector[2] << 16) | (sector[3] << 24);
    if (magic != RAMFS_MAGIC) return -1;

    /* 读取数据大小 */
    ramfs_used = sector[4] | (sector[5] << 8);

    /* 读数据扇区 */
    for (int s = 0; s < 128; s++) {
        uint32_t offset = s * 512;
        if (offset >= ramfs_used) break;
        ata_read_sector(RAMFS_DISK_LBA + 1 + s, ramfs_data + offset);
    }

    /* 简化：我们不恢复文件元数据，只恢复数据区 */
    /* 真正的文件系统需要存文件表，这里简化处理 */

    return 0;
}
