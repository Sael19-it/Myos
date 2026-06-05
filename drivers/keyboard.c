#include "keyboard.h"
#include <stdint.h>

#define SC_UP    0x48
#define SC_DOWN  0x50
#define SC_LEFT  0x4B
#define SC_RIGHT 0x4D

static inline uint8_t inb(uint16_t port) {
    uint8_t r;
    __asm__ volatile ("inb %1, %0" : "=a"(r) : "Nd"(port));
    return r;
}

static const char sc_map[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0, 'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,'\\','z','x','c','v','b','n','m',',','.','/',0,'*',
    0,' ',0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
};

#define KBUF_SIZE 256
static char kbuf[KBUF_SIZE];
static int  kbuf_head = 0;
static int  kbuf_tail = 0;
static int  extended  = 0;

static int mouse_active = 0;  /* 0 = descartar datos del mouse */

void keyboard_set_mouse_active(int v) { mouse_active = v; }

static void kbuf_push(char c) {
    int next = (kbuf_head + 1) % KBUF_SIZE;
    if (next != kbuf_tail) {
        kbuf[kbuf_head] = c;
        kbuf_head = next;
    }
}

extern void mouse_process_byte(unsigned char data);

void keyboard_irq_handler() {
    /* Drenar TODO el buffer de una vez para no saturarlo */
    int limit = 16;
    while (limit-- > 0) {
        uint8_t status = inb(0x64);
        if (!(status & 0x01)) break;  /* no hay mas datos */

        uint8_t data = inb(0x60);

        if (status & 0x20) {
            /* dato del mouse */
            if (mouse_active) mouse_process_byte(data);
            /* si no esta activo, simplemente descartar */
            continue;
        }

        /* dato del teclado */
        if (data == 0xE0) { extended = 1; continue; }
        if (data & 0x80)  { extended = 0; continue; }

        if (extended) {
            extended = 0;
            if      (data == SC_UP)    kbuf_push(KEY_UP);
            else if (data == SC_DOWN)  kbuf_push(KEY_DOWN);
            else if (data == SC_LEFT)  kbuf_push(KEY_LEFT);
            else if (data == SC_RIGHT) kbuf_push(KEY_RIGHT);
            continue;
        }

        char c = sc_map[data & 0x7F];
        if (c) kbuf_push(c);
    }
}

void keyboard_init() {
    kbuf_head    = 0;
    kbuf_tail    = 0;
    extended     = 0;
    mouse_active = 0;
}

char keyboard_getchar() {
    if (kbuf_head == kbuf_tail) return 0;
    char c = kbuf[kbuf_tail];
    kbuf_tail = (kbuf_tail + 1) % KBUF_SIZE;
    return c;
}
