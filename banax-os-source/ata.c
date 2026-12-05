/* BANAX - ATA/IDE PIO 驱动实现 */
#include "ata.h"

/* ATA 端口定义 (Primary Channel) */
#define ATA_DATA        0x1F0
#define ATA_ERROR       0x1F1
#define ATA_FEATURE     0x1F1
#define ATA_SECTOR_CNT  0x1F2
#define ATA_LBA_LOW     0x1F3
#define ATA_LBA_MID     0x1F4
#define ATA_LBA_HIGH    0x1F5
#define ATA_DRIVE_HEAD  0x1F6
#define ATA_STATUS      0x1F7
#define ATA_COMMAND     0x1F7

#define ATA_BSY         0x80  /* 忙 */
#define ATA_DRDY        0x40  /* 设备就绪 */
#define ATA_DRQ         0x08  /* 请求数据 */
#define ATA_ERR         0x01  /* 错误 */

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    asm volatile ("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

static inline void outb(uint16_t port, uint8_t val) {
    asm volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}

static inline void outsw(uint16_t port, const uint8_t* data, uint32_t count) {
    asm volatile("rep outsw" : : "S"(data), "d"(port), "c"(count));
}

static inline void insw(uint16_t port, uint8_t* data, uint32_t count) {
    asm volatile("rep insw" : : "D"(data), "d"(port), "c"(count) : "memory");
}

static void ata_wait_bsy(void) {
    while (inb(ATA_STATUS) & ATA_BSY);
}

static void ata_wait_drq(void) {
    while (1) {
        uint8_t status = inb(ATA_STATUS);
        if (status & ATA_ERR) return;
        if (status & ATA_DRQ) return;
    }
}

int ata_detect(void) {
    /* 选择主盘 */
    outb(ATA_DRIVE_HEAD, 0xA0);
    ata_wait_bsy();

    /* 读 LBA  mid/high 看是不是有硬盘 */
    outb(ATA_LBA_MID, 0x55);
    outb(ATA_LBA_HIGH, 0xAA);

    uint8_t mid = inb(ATA_LBA_MID);
    uint8_t high = inb(ATA_LBA_HIGH);

    return (mid == 0x55 && high == 0xAA);
}

void ata_init(void) {
    ata_wait_bsy();
}

int ata_read_sector(uint32_t lba, uint8_t* buffer) {
    ata_wait_bsy();

    /* 选择主盘，LBA 模式 */
    outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    ata_wait_bsy();

    /* 扇区数 = 1 */
    outb(ATA_SECTOR_CNT, 1);
    outb(ATA_LBA_LOW, lba & 0xFF);
    outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_LBA_HIGH, (lba >> 16) & 0xFF);

    /* 发送读命令 */
    outb(ATA_COMMAND, 0x20);  /* READ SECTOR */

    ata_wait_drq();

    if (inb(ATA_STATUS) & ATA_ERR) return -1;

    /* 读 256 个字 = 512 字节 */
    insw(ATA_DATA, buffer, 256);

    return 0;
}

int ata_write_sector(uint32_t lba, const uint8_t* buffer) {
    ata_wait_bsy();

    outb(ATA_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    ata_wait_bsy();

    outb(ATA_SECTOR_CNT, 1);
    outb(ATA_LBA_LOW, lba & 0xFF);
    outb(ATA_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_LBA_HIGH, (lba >> 16) & 0xFF);

    /* 发送写命令 */
    outb(ATA_COMMAND, 0x30);  /* WRITE SECTOR */

    ata_wait_drq();

    if (inb(ATA_STATUS) & ATA_ERR) return -1;

    outsw(ATA_DATA, buffer, 256);

    /* 等待写入完成 */
    ata_wait_bsy();

    return 0;
}
