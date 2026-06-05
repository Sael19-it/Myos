#include "mouse.h"
extern void keyboard_set_mouse_active(int v);
#include "vga.h"
#include <stdint.h>

static inline void outb(uint16_t port, uint8_t val) {
    __asm__ volatile ("outb %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile ("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}
static void io_delay() {
    for (volatile int i = 0; i < 50000; i++)
        __asm__ volatile ("nop");
}

static int mouse_x   = 40;
static int mouse_y   = 12;
static int mouse_btn = 0;

#define MOUSE_MIN_X 0
#define MOUSE_MAX_X 79
#define MOUSE_MIN_Y 2
#define MOUSE_MAX_Y 23

static uint16_t cursor_saved   = 0;
static int      cursor_drawn_x = -1;
static int      cursor_drawn_y = -1;
static volatile uint16_t* VGA_MEM = (volatile uint16_t*)0xB8000;

static void cursor_erase() {
    if (cursor_drawn_x < 0) return;
    VGA_MEM[cursor_drawn_y * 80 + cursor_drawn_x] = cursor_saved;
    cursor_drawn_x = -1;
}

static void cursor_draw() {
    cursor_drawn_x = mouse_x;
    cursor_drawn_y = mouse_y;
    cursor_saved   = VGA_MEM[cursor_drawn_y * 80 + cursor_drawn_x];
    uint8_t attr = (cursor_saved >> 8) & 0xFF;
    uint8_t fg   = attr & 0x0F;
    uint8_t bg   = (attr >> 4) & 0x0F;
    uint8_t inv  = (fg << 4) | bg;
    uint8_t ch   = cursor_saved & 0xFF;
    if (ch == 0 || ch == ' ') ch = 0xDB;
    VGA_MEM[cursor_drawn_y * 80 + cursor_drawn_x] =
        (uint16_t)ch | ((uint16_t)inv << 8);
}

static uint8_t mouse_cycle = 0;
static uint8_t mouse_packet[3];

/* Recibe el byte ya leido del puerto 0x60 */
void mouse_process_byte(unsigned char data) {
    switch (mouse_cycle) {
        case 0:
            if (!(data & 0x08)) return;
            mouse_packet[0] = data;
            mouse_cycle = 1;
            break;
        case 1:
            mouse_packet[1] = data;
            mouse_cycle = 2;
            break;
        case 2:
            mouse_packet[2] = data;
            mouse_cycle = 0;
            mouse_btn = mouse_packet[0] & 0x07;
            int dx = (int)mouse_packet[1] - ((mouse_packet[0] & 0x10) ? 256 : 0);
            int dy = (int)mouse_packet[2] - ((mouse_packet[0] & 0x20) ? 256 : 0);
            dx /= 3; dy /= 3;
            cursor_erase();
            mouse_x += dx;
            mouse_y -= dy;
            if (mouse_x < MOUSE_MIN_X) mouse_x = MOUSE_MIN_X;
            if (mouse_x > MOUSE_MAX_X) mouse_x = MOUSE_MAX_X;
            if (mouse_y < MOUSE_MIN_Y) mouse_y = MOUSE_MIN_Y;
            if (mouse_y > MOUSE_MAX_Y) mouse_y = MOUSE_MAX_Y;
            cursor_draw();
            break;
    }
}

/* Mantener por compatibilidad con idt_asm.asm */
void mouse_irq_handler() {
    if (inb(0x64) & 0x01)
        mouse_process_byte(inb(0x60));
}

void mouse_init() {
    outb(0x64, 0xA8); io_delay();
    outb(0x64, 0xD4); io_delay();
    outb(0x60, 0xF4); io_delay(); io_delay();
    if (inb(0x64) & 0x01) inb(0x60);
    mouse_cycle = 0;
    keyboard_set_mouse_active(1);
}

int mouse_get_x()       { return mouse_x; }
int mouse_get_y()       { return mouse_y; }
int mouse_get_buttons() { return mouse_btn; }
