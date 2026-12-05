/* BANAX - ATA/IDE 硬盘驱动 (PIO 模式) */
#ifndef ATA_H
#define ATA_H

#include "vga.h"

#define ATA_SECTOR_SIZE 512

void ata_init(void);
int ata_read_sector(uint32_t lba, uint8_t* buffer);
int ata_write_sector(uint32_t lba, const uint8_t* buffer);
int ata_detect(void);

#endif
