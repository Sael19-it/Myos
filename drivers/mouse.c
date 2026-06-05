#include "mouse.h"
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

static int mouse_x      = 40;
static int mouse_y      = 12;
static int mouse_btn    = 0;
static int mouse_ready  = 0;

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
    /* Cursor: bloque solido blanco sobre rojo - siempre visible */
    uint8_t cursor_attr = (0x0F << 4) | 0x04; /* rojo bg, blanco fg */
    VGA_MEM[cursor_drawn_y * 80 + cursor_drawn_x] =
        (uint16_t)0xDB | ((uint16_t)cursor_attr << 8);
}

static uint8_t mouse_cycle = 0;
static uint8_t mouse_packet[3];

static void process_packet() {
    mouse_btn = mouse_packet[0] & 0x07;
    int dx = (int)mouse_packet[1] - ((mouse_packet[0] & 0x10) ? 256 : 0);
    int dy = (int)mouse_packet[2] - ((mouse_packet[0] & 0x20) ? 256 : 0);
    dx /= 2; dy /= 2;
    cursor_erase();
    mouse_x += dx;
    mouse_y -= dy;
    if (mouse_x < MOUSE_MIN_X) mouse_x = MOUSE_MIN_X;
    if (mouse_x > MOUSE_MAX_X) mouse_x = MOUSE_MAX_X;
    if (mouse_y < MOUSE_MIN_Y) mouse_y = MOUSE_MIN_Y;
    if (mouse_y > MOUSE_MAX_Y) mouse_y = MOUSE_MAX_Y;
    cursor_draw();
}

/* Llamado desde keyboard_irq_handler cuando detecta dato del mouse */
void mouse_process_byte(unsigned char data) {
    if (!mouse_ready) return;
    switch (mouse_cycle) {
        case 0:
            if (!(data & 0x08)) { mouse_cycle = 0; return; }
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
            process_packet();
            break;
    }
}

/* Tambien llamado desde IRQ12 si llega */
void mouse_irq_handler() {
    if (!mouse_ready) { inb(0x60); return; }
    uint8_t status = inb(0x64);
    if (status & 0x01) mouse_process_byte(inb(0x60));
}

void mouse_init() {
    /* Paso 1: habilitar puerto auxiliar */
    outb(0x64, 0xA8);
    for (volatile int i = 0; i < 100000; i++);

    /* Paso 2: habilitar IRQ12 en el config byte */
    outb(0x64, 0x20);
    for (volatile int i = 0; i < 100000; i++);
    uint8_t cfg = inb(0x60);
    cfg |=  0x02;
    cfg &= ~0x20;
    outb(0x64, 0x60);
    for (volatile int i = 0; i < 100000; i++);
    outb(0x60, cfg);
    for (volatile int i = 0; i < 100000; i++);

    /* Paso 3: enviar F4 al mouse */
    outb(0x64, 0xD4);
    for (volatile int i = 0; i < 100000; i++);
    outb(0x60, 0xF4);
    for (volatile int i = 0; i < 100000; i++);

    /* Paso 4: drenar buffer */
    for (int i = 0; i < 8; i++) {
        for (volatile int j = 0; j < 10000; j++);
        if (inb(0x64) & 0x01) inb(0x60);
    }

    mouse_cycle = 0;
    mouse_ready = 1;
    cursor_draw();
}

int mouse_get_x()       { return mouse_x; }
int mouse_get_y()       { return mouse_y; }
int mouse_get_buttons() { return mouse_btn; }
