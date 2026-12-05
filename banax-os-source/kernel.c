/* BANAX 内核主函数 v0.9.1 */
#include "vga.h"
#include "keyboard.h"
#include "shell.h"
#include "ramfs.h"
#include "ata.h"
#include "bx_apps.h"

void kernel_main(void) {
    vga_initialize();
    keyboard_init();
    ramfs_init();
    ata_init();
    bx_apps_init();

    /* 尝试从硬盘加载文件 */
    if (ata_detect()) {
        ramfs_load_from_disk();
    }

    shell_run();
}
