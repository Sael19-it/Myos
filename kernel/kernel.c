#include "gdt.h"
#include "idt.h"
#include "../drivers/vga.h"
#include "../drivers/keyboard.h"
#include "../drivers/timer.h"
#include "../drivers/ui.h"
#include "../drivers/mouse.h"
#include "../shell/shell.h"
#include "../drivers/timer.h"

void kernel_main(void) {
    gdt_init();
    idt_init();
    vga_init();
    keyboard_init();
    timer_init();
    timer_init();

    __asm__ volatile ("sti");

    ui_boot_screen();
    ui_draw_desktop();
    shell_run();

    for(;;) {}
}
