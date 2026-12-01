/* HelloOS */
#include <kernel.h>
#include <stdio2.h>
#include <drv/idt.h>

extern uint8_t _kernel_base[];
extern uint8_t _malloc_base[];
multiboot_info_t *mbi;

#define MULTIBOOT_CHECK_FLAG(flags, flag) (((flags) & (flag)) == (flag))

void print_bootinfo() {
	printf("[BOOTLOADER REPORTED INFO]\n");

	if(MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_BOOT_LOADER_NAME))
		printf("Bootloader: %s\n", (char*)mbi->boot_loader_name);

	printf("Kernel base addr: 0x%x\n", _kernel_base);
	printf("Kernel end addr: 0x%x\n", _malloc_base);

	// printf("Available RAM: %dmb\n", mbi->mem_upper / 1024);

	if(MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_FRAMEBUFFER_INFO)) {
		printf("Framebuffer info:\n");
		printf("  ptr:  : 0x%x\n", mbi->framebuffer_addr);
		printf("  size  : %dx%d\n", mbi->framebuffer_width, mbi->framebuffer_height);
		printf("  pitch : %d\n", mbi->framebuffer_pitch);
		printf("  bpp   : %d\n", mbi->framebuffer_bpp);
	}

	if(MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_VBE_INFO)) {
		printf("VBE mode: 0x%x\n", mbi->vbe_mode);
	}

	if(MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_CMDLINE)) {
		printf("Kernel arguments: %s\n", (char*)mbi->cmdline);
	}

	if(!MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_MEM_MAP))
		return;

    /* Loop through the memory map and display the values */
    int totalSize = 0;
    int i;
    for(i = 0; i < mbi->mmap_length; i += sizeof(multiboot_memory_map_t)) {
        multiboot_memory_map_t* mmmt = 
            (multiboot_memory_map_t*) (mbi->mmap_addr + i);

        //printf("Start Addr: %x | Length: %x | Size: %x | Type: %d\n",
           // mmmt->addr, mmmt->len, mmmt->size, mmmt->type);

        if(mmmt->type == MULTIBOOT_MEMORY_AVAILABLE) {
            totalSize += mmmt->len;
        }
    }

    printf("Total memory map size: %dMB\n", totalSize / 1024 / 1024);
}

void test_drawing() {
    int ballx = 5;
    int bally = 5;
    int speedx = 5;
    int speedy = 5;
    int scale = 8;

    int width = canvas.width / scale;
    int height = canvas.height / scale;

    for(int x = 0; x < 512; x++) {
		_clearscreen();

        canvas_drawline(4, 4, canvas.width - 4, 4, 0xFFFFFF);
        canvas_drawline(4, 4, 4, canvas.height - 4, 0xFFFFFF);
        canvas_drawline(4, canvas.height - 4, canvas.width - 4, canvas.height - 4, 0xFFFFFF);
        canvas_drawline(canvas.width - 4, 4, canvas.width - 4, canvas.height - 4, 0xFFFFFF);

        canvas_fillrect(ballx * scale, bally * scale, scale, scale, 0x00FFFF);

        _movecursor(2, 1);
        printf("Pong");
        
        canvas_swap();

        ballx += speedx;
        bally += speedy;

        if(ballx <= 0)
            speedx = 1;
        if(ballx >= width)
            speedx = -1;
        if(bally <= 0)
            speedy = 1;
        if(bally >= height)
            speedy = -1;
	}
}

void test_menu() {
    struct menuentry {
        char name[8];
    };
    struct menuentry entries[] = { 
        {"Item 1"},
        {"Item 2"},
        {"Item 3"},
        {"Exit"},
    };
    int selected = 0;

    KeyboardKey* key;
    bool isOpen = true;
    while(isOpen) {
        _clearscreen();
        _resetline();

        _setfg(0xF0F0F0);
        printf("Test menu.\nUse ESQ to exit, W/S to move selection and enter to select.\n\n");
        _resetcolors();

        int p = 8;
        for(int i = 0; i < 4; i++) {
            // _setbg(0xFFFFFF);
            // _setfg(0x000000);

            if(i == selected)
                printf("[%s]", entries[i].name);
            else
                printf("%s", entries[i].name);

            _newline();
            //_resetcolors();
        }

        key = keyboard_read();

        switch (key->num)
        {
        case KEY_ESC:
            isOpen = false;
            break;
        case KEY_W:
            selected -= 1;
            if(selected < 0) selected = 3;
            break;
        case KEY_S:
            selected += 1;
            if(selected >= 4) selected = 0;
            break;
        case KEY_ENTER:
            if(selected == 3) isOpen = false;
            break;
        default:
            break;
        }
    }
}

void new_shell() {
	char* input = malloc(sizeof(char) * 64);

	for(;;) {
		// Show shell prefix
		_puts((char*) SHELL_PROMPT);

		// Clear input string
		memset(input, 0x00, sizeof(char) * 64);

		// Read line from input
		kreadl(input);
		_newline();

		// Parse arguments
		char* args[16];
		int argc = 0;
		parse_args(input, &argc, args);
		if(argc == 0)
			continue;
		char* cmd = trim(args[0]);

		if(strcmp(cmd, "bootinfo") == 0) {
			print_bootinfo();
		} else if(strcmp(cmd, "testdraw") == 0) {
			test_drawing();
		} else if(strcmp(cmd, "testmenu") == 0) {
			test_menu();
		} else if(strcmp(cmd, "help") == 0) {
			printf("Commands: bootinfo testdraw testmenu ls cat rm help\n");
		} else if(strcmp(cmd, "ls") == 0) {
			char *target = "/";
			if(argc > 1)
				target = args[1];
			if(fat_list(target) != 0)
				printf("ls: no such file or directory\n");
		} else if(strcmp(cmd, "cat") == 0) {
			if(argc < 2) {
				printf("Usage: cat <file>\n");
			} else {
				FILE *f = fopen(args[1], "r");
				if(!f) {
					printf("cat: no such file\n");
				} else {
					char *b = malloc(513);
					size_t r;
					while((r = fread(b, 1, 512, f)) > 0) {
						b[r] = '\0';
						printf("%s", b);
					}
					free(b);
					fclose(f);
					printf("\n");
				}
			}
		} else if(strcmp(cmd, "rm") == 0) {
			if(argc < 2) {
				printf("Usage: rm <file>\n");
			} else {
				int rmc = fat_remove(args[1]);
				if(rmc == -1)
					printf("rm: no such file\n");
				else if(rmc == -2)
					printf("rm: is a directory\n");
			}
		} else if(strcmp(cmd, "reboot") == 0) {
			outb(0x64, 0xFE);
			port_word_out(0x604, 0x2000);
			printf("Reboot failed\n");
		} else if(strcmp(cmd, "poweroff") == 0) {
			port_word_out(0x604, 0x2000);
			port_word_out(0xB004, 0x2000);
			printf("It is now safe to turn off your computer\n");
			for(;;) {
				__asm__ volatile("hlt");
			}
		} else if(strcmp(cmd, "panic") == 0) {
			char *msg = strchr(input, ' ');
			if(msg)
				msg = trim(msg);
			if(!msg || *msg == '\0')
				msg = "Kernel panic requested";
			kpanic(msg);
		} else {
			printf("Unknown command: %s\n", cmd);
		}
		for(int fi = 0; fi < argc; fi++)
			free(args[fi]);
	}
}

/* Init early stuff */
void init_early(unsigned long magic, unsigned long addr) {
    serial_init();
    idt_init();

    /* Check multiboot magic */
  	if(magic != MULTIBOOT_BOOTLOADER_MAGIC) {
		// This panic can be seen only in serial port
		// Because canvas isn't initialized yet
      	kprintf("Magic number is 0x%x, but expect 0x%x\n", (unsigned) magic, MULTIBOOT_BOOTLOADER_MAGIC);
      	kpanic("Invalid multiboot magic number!");
    }

  	mbi = (multiboot_info_t *) addr;

    if(MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_MEM_MAP)) {
        int i;
        for(i = 0; i < mbi->mmap_length; i += sizeof(multiboot_memory_map_t)) {
            multiboot_memory_map_t* mmmt =
                (multiboot_memory_map_t*) (mbi->mmap_addr + i);
            (void)mmmt;
        }
    }

	mm_init((uint32_t)_malloc_base);
}

void init_base() {
	keyboard_init();
	fat_init();
}

void motd() {
	FILE *file = fopen("/etc/motd", "r");
	kassert(file != NULL, "Motd file not found!");
	char buff[256];
	fread(buff, 256, 1, file);
	printf("\n%s\n", buff);
	fclose(file);
}

void kmain(unsigned long magic, unsigned long addr) {
	init_early(magic, addr);
    {
    	if(!MULTIBOOT_CHECK_FLAG(mbi->flags, MULTIBOOT_INFO_FRAMEBUFFER_INFO))
    		kpanic("No framebuffer from bootloader (boot with GRUB + gfxpayload)!");
    	canvas_init(
			(uint8_t*)mbi->framebuffer_addr,
			mbi->framebuffer_width,
			mbi->framebuffer_height,
			mbi->framebuffer_bpp,
			mbi->framebuffer_pitch
		);

        _clearscreen();
        _resetline();
	}
	init_base();

	kprintf("Kernel successful loaded\n");

    motd();

    new_shell();

	// This function not should be finished
    kpanic("kmain is ended");
}