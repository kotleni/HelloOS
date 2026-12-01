#include <kernel.h>
#include <misc/string.h>
#include <misc/malloc.h>
#include <misc/memory.h>

int chx = 1;
int chy = 1;

int _outputfg = 0xFFFFFF;
int _outputbg = 0x000000;

void _setfg(int color) {
	_outputfg = color;
}

void _setbg(int color) {
	_outputbg = color;
}

void _resetcolors() {
	_setbg(0x000000);
    _setfg(0xFFFFFF);
}

void _putch(char ch) {
	_putchnoswap(ch);
	canvas_swap();
}

void _putchnoswap(char ch) {
	if(!canvas.backbuffer)
		return;
	if(ch == '\n') {
		_newline();
		return;
	}

	int max_cols = canvas.width / 9;
	if(max_cols <= 0)
		max_cols = 80;
	if(chx >= max_cols)
		_newline();

	canvas_drawchar(ch, chx, chy, _outputfg, _outputbg);
	chx++;
}

void _puts(char *str) {
	int len = strlen(str);
	for(int i = 0; i < len; i++) {
		_putchnoswap(str[i]);
	}
	canvas_swap();
}

void _resetline() {
	chx = 0;
	chy = 0;
}

void _movecursor(int x, int y) {
	chx = x;
	chy = y;
}

void _pushcursor(int x, int y) {
	chx += x;
	chy += y;
}

void _newline() {
	chx = 0;
	chy++;

	int max_rows = canvas.height / 16;
	if(max_rows <= 0)
		max_rows = 25;
	if(chy >= max_rows) {
		int line_px = 16;
		int scroll_bytes = line_px * canvas.pitch;
		int total = canvas.height * canvas.pitch;
		if(scroll_bytes < total) {
			memcpy(canvas.backbuffer, canvas.backbuffer + scroll_bytes, total - scroll_bytes);
			memset(canvas.backbuffer + (total - scroll_bytes), 0, scroll_bytes);
		}
		chy = max_rows - 1;
		canvas_swap();
	}
}

void _clearscreen() {
	memset(canvas.backbuffer, 0, canvas.height * canvas.pitch);
	canvas_swap();
}

int printf(char *fmt, ...) {
	char buf[1024] = {-1};
	va_list args;
	va_start(args, fmt);
	int out = vasprintf(buf, fmt, args);
	/* We're done with our arguments */
	va_end(args);
	if(out > 1023)
		out = 1023;
    for(int i = 0; i < out; i += 1) {
        _putchnoswap(buf[i]);
		serial_writec(buf[i]);
    }
	canvas_swap();
	return out;
}

int kprintf(char *fmt, ...) {
    _puts("[KERN] ");
    char buf[1024] = {-1};
	va_list args;
	va_start(args, fmt);
	int out = vasprintf(buf, fmt, args);
	/* We're done with our arguments */
	va_end(args);
	if(out > 1023)
		out = 1023;
    for(int i = 0; i < out; i += 1) {
        _putchnoswap(buf[i]);
		serial_writec(buf[i]);
    }
	canvas_swap();
	return out;
}

void kpanic(char* message) {
    __asm__ volatile("cli");
    const char *p1 = "\n========[PANIC]========\n";
    const char *p2 = "\n=======================\n";
    for(const char *s = p1; *s; s++)
        serial_writec(*s);
    for(const char *s = message; *s; s++)
        serial_writec(*s);
    for(const char *s = p2; *s; s++)
        serial_writec(*s);
    _puts("\n========[PANIC]========\n");
    _puts(message);
    _puts("\n=======================\n");

    for(;;) {
        __asm__ volatile("hlt");
    }
}

void kassert(bool is_ok, char* fail_message) {
	if(is_ok) return;

	int msg_len = strlen(fail_message);
	char* line = malloc((sizeof(char) * msg_len) + 16);
	line[0] = '\0';
	strcat(line, "ASSERT FAIED:\n");
	strcat(line, fail_message);
	kpanic(line);
}

void kreadl(char* input) {
	int cursor = 0;
	KeyboardKey* key;
	for(;;) {
		key = keyboard_read();

		switch(key->num) {
			case KEY_ENTER:
				return;
			case KEY_BACKSPACE:
				if(cursor == 0) continue;

            	cursor -= 1;
            	input[cursor] = '\0';

            	_pushcursor(-1, 0);
            	_putch(' ');
            	_pushcursor(-1, 0);
				break;
			default:
				if(cursor >= 63)
					break;
				input[cursor] = key->ascii;
				input[cursor + 1] = '\0';
            	_putch(key->ascii);

            	cursor += 1;
				break;
		}
	}
}