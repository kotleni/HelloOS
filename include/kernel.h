#ifndef H_KERNEL
#define H_KERNEL

#include <types.h>
#include <defines.h>
#include <multiboot.h>

#include <drv/canvas.h>
#include <drv/keyboard.h>
#include <drv/serial.h>

#include <misc/ports.h>

/**
 * (Kernel) Print a formatted string.
 * %s, %c, %x, %d, %%
 *
 * @param fmt Formatted string to print
 * @param ... Additional arguments to format
 */
int printf(char *fmt, ...);
int kprintf(char *fmt, ...);
void kpanic(char* message);
void kassert(bool is_ok, char* fail_message);
void kreadl(char* input);

void _setfg(int color);
void _setbg(int color);
void _resetcolors();
void _putch(char ch);
void _putchnoswap(char ch);
void _puts(char *str);
void _resetline();
void _movecursor(int x, int y);
void _pushcursor(int x, int y);
void _newline();
void _clearscreen();

#endif