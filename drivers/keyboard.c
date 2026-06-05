#include "keyboard.h"
#include <stdint.h>

#define SC_UP    0x48
#define SC_DOWN  0x50
#define SC_LEFT  0x4B
#define SC_RIGHT 0x4D

/* Scancodes especiales */
#define SC_LSHIFT 0x2A
#define SC_RSHIFT 0x36
#define SC_CAPS   0x3A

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

static const char sc_map_shift[128] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b',
    '\t','Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0, 'A','S','D','F','G','H','J','K','L',':','"','~',
    0,'|','Z','X','C','V','B','N','M','<','>','?',0,'*',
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
static int  shift     = 0;
static int  capslock  = 0;

static void kbuf_push(char c) {
    int next = (kbuf_head + 1) % KBUF_SIZE;
    if (next != kbuf_tail) { kbuf[kbuf_head] = c; kbuf_head = next; }
}

extern void mouse_process_byte(unsigned char data);

void keyboard_irq_handler() {
    for (int i = 0; i < 32; i++) {
        uint8_t status = inb(0x64);
        if (!(status & 0x01)) break;

        uint8_t data = inb(0x60);

        if (status & 0x20) {
            mouse_process_byte(data);
            continue;
        }

        /* key release */
        if (data & 0x80) {
            uint8_t sc = data & 0x7F;
            if (sc == SC_LSHIFT || sc == SC_RSHIFT) shift = 0;
            extended = 0;
            continue;
        }

        if (data == 0xE0) { extended = 1; continue; }

        if (extended) {
            extended = 0;
            if      (data == SC_UP)    kbuf_push(KEY_UP);
            else if (data == SC_DOWN)  kbuf_push(KEY_DOWN);
            else if (data == SC_LEFT)  kbuf_push(KEY_LEFT);
            else if (data == SC_RIGHT) kbuf_push(KEY_RIGHT);
            continue;
        }

        /* teclas modificadoras */
        if (data == SC_LSHIFT || data == SC_RSHIFT) { shift = 1; continue; }
        if (data == SC_CAPS) { capslock = !capslock; continue; }

        /* caracter normal */
        char c;
        if (shift) {
            c = sc_map_shift[data & 0x7F];
        } else {
            c = sc_map[data & 0x7F];
            /* aplicar capslock solo a letras */
            if (capslock && c >= 'a' && c <= 'z') c -= 32;
        }
        if (c) kbuf_push(c);
    }
}

void keyboard_init() {
    kbuf_head = 0; kbuf_tail = 0;
    extended = 0; shift = 0; capslock = 0;
}

char keyboard_getchar() {
    if (kbuf_head == kbuf_tail) return 0;
    char c = kbuf[kbuf_tail];
    kbuf_tail = (kbuf_tail + 1) % KBUF_SIZE;
    return c;
}

char keyboard_getchar_wait(void) {
    char c;
    while ((c = keyboard_getchar()) == 0) {
        __asm__ volatile ("sti; hlt");
    }
    return c;
}
