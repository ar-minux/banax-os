/* BANAX - 简单图形系统 (VGA Mode 13h) */
#ifndef GRAPHICS_H
#define GRAPHICS_H

void gfx_init(void);
void gfx_putpixel(int x, int y, unsigned char color);
void gfx_draw_rect(int x, int y, int w, int h, unsigned char color);
void gfx_draw_circle(int cx, int cy, int r, unsigned char color);
void gfx_demo(void);
void gfx_textmode(void);

#endif
