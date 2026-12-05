BANAX 内核 Makefile

CC = gcc
LD = ld
AS = nasm

CFLAGS = -m32 -nostdlib -nostdinc -fno-builtin -fno-stack-protector \
         -fno-pic -Wall -Wextra -Werror -I.

LDFLAGS = -m elf_i386 -T linker.ld

# 源文件
C_SRCS = kernel.c vga.c keyboard.c shell.c
ASM_SRCS = boot.s

OBJS = $(C_SRCS:.c=.o) $(ASM_SRCS:.s=.o)

all: banax.iso

# 编译 C 文件
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 编译汇编文件
%.o: %.s
	$(CC) $(CFLAGS) -c $< -o $@

# 链接内核
banax.bin: $(OBJS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# 制作 ISO
banax.iso: banax.bin
	mkdir -p iso/boot/grub
	cp banax.bin iso/boot/
	cat > iso/boot/grub/grub.cfg << 'EOF'
set timeout=0
set default=0
menuentry "BANAX" {
    multiboot /boot/banax.bin
}
EOF
	grub-mkrescue -o banax.iso iso

clean:
	rm -rf *.o *.bin iso banax.iso

.PHONY: all clean
