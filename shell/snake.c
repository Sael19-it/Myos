#include "../drivers/vga.h"
#include "../drivers/keyboard.h"

#define ROWS  18
#define COLS  38
#define XOFF  6
#define YOFF  4
#define MAXLEN 100

static int sx[MAXLEN], sy[MAXLEN], slen;
static int fx, fy;
static int dx, dy;
static int dead;
static int score;

static void put(int row, int col, char c, uint8_t color) {
    vga_put_at(row, col, c, color);
}

static void draw_border() {
    for (int x = 0; x < COLS+2; x++) {
        put(YOFF-1,    XOFF-1+x, '#', VGA_LIGHT_CYAN);
        put(YOFF+ROWS, XOFF-1+x, '#', VGA_LIGHT_CYAN);
    }
    for (int y = 0; y < ROWS+2; y++) {
        put(YOFF-1+y, XOFF-1,      '#', VGA_LIGHT_CYAN);
        put(YOFF-1+y, XOFF+COLS,   '#', VGA_LIGHT_CYAN);
    }
}

static void draw_snake() {
    put(YOFF+sy[0], XOFF+sx[0], '@', VGA_LIGHT_GREEN);
    for (int i=1; i<slen; i++)
        put(YOFF+sy[i], XOFF+sx[i], 'o', VGA_GREEN);
}

static void erase_tail() {
    put(YOFF+sy[slen-1], XOFF+sx[slen-1], ' ', VGA_BLACK);
}

static void draw_food() {
    put(YOFF+fy, XOFF+fx, '*', VGA_LIGHT_RED);
}

static void spawn_food() {
    for (int r = 1; r < ROWS-1; r++) {
        for (int c = 1; c < COLS-1; c++) {
            int ok = 1;
            for (int i = 0; i < slen; i++)
                if (sy[i]==r && sx[i]==c) { ok=0; break; }
            if (ok) { fy=r; fx=c; return; }
        }
    }
}

static void draw_score() {
    vga_set_color(VGA_LIGHT_BROWN, VGA_BLACK);
    vga_set_cursor(YOFF+ROWS+1, XOFF);
    vga_print("Score: ");
    char tmp[8]; int ti=0, s=score;
    if (s==0) tmp[ti++]='0';
    else { while(s){tmp[ti++]='0'+(s%10);s/=10;} }
    for (int j=ti-1;j>=0;j--) vga_putchar(tmp[j]);
}

static void print_at(int row, int col, const char* s, uint8_t color) {
    for (int i=0; s[i]; i++)
        put(row, col+i, s[i], color);
}

void snake_run() {
    vga_clear();

    /* titulo */
    print_at(1, XOFF, "SNAKE - WASD mover, Q salir", VGA_LIGHT_GREEN);

    /* init - centro exacto */
    slen=3; dx=0; dy=0; dead=0; score=0;
    sx[0]=COLS/2;   sy[0]=ROWS/2;
    sx[1]=COLS/2-1; sy[1]=ROWS/2;
    sx[2]=COLS/2-2; sy[2]=ROWS/2;

    spawn_food();
    draw_border();
    draw_snake();
    draw_food();
    draw_score();

    /* mostrar posicion inicial */
    print_at(YOFF+ROWS/2-2, XOFF+COLS/2-9, "Serpiente al centro!", VGA_WHITE);
    print_at(YOFF+ROWS/2-1, XOFF+COLS/2-9, "Presiona W/A/S/D    ", VGA_WHITE);

    /* esperar direccion */
    while (keyboard_getchar());
    while (!dead) {
        unsigned char c = keyboard_getchar_wait();
        if (c=='w'||c=='W') { dx=0;  dy=-1; break; }
        if (c=='s'||c=='S') { dx=0;  dy=1;  break; }
        if (c=='a'||c=='A') { dx=-1; dy=0;  break; }
        if (c=='d'||c=='D') { dx=1;  dy=0;  break; }
        if (c=='q'||c=='Q') { dead=1; break; }
    }

    /* borrar mensaje */
    print_at(YOFF+ROWS/2-2, XOFF+COLS/2-9, "                    ", VGA_BLACK);
    print_at(YOFF+ROWS/2-1, XOFF+COLS/2-9, "                    ", VGA_BLACK);

    /* loop principal */
    while (!dead) {
        /* delay - velocidad jugable */
        for (volatile int d = 0; d < 60000000; d++) __asm__ volatile("nop");

        /* input */
        unsigned char c = keyboard_getchar();
        if ((c=='w'||c=='W') && dy!=1)  { dx=0;  dy=-1; }
        if ((c=='s'||c=='S') && dy!=-1) { dx=0;  dy=1;  }
        if ((c=='a'||c=='A') && dx!=1)  { dx=-1; dy=0;  }
        if ((c=='d'||c=='D') && dx!=-1) { dx=1;  dy=0;  }
        if (c=='q'||c=='Q') break;

        /* mover */
        int nx = sx[0]+dx;
        int ny = sy[0]+dy;

        /* colision pared */
        if (nx<0||nx>=COLS||ny<0||ny>=ROWS) { dead=1; break; }

        /* colision cuerpo */
        for (int i=1; i<slen; i++)
            if (sx[i]==nx && sy[i]==ny) { dead=1; break; }
        if (dead) break;

        erase_tail();
        for (int i=slen-1; i>0; i--) { sx[i]=sx[i-1]; sy[i]=sy[i-1]; }
        sx[0]=nx; sy[0]=ny;

        if (nx==fx && ny==fy) {
            score+=10;
            if (slen<MAXLEN) slen++;
            spawn_food();
            draw_food();
            draw_score();
        }

        draw_snake();
    }

    /* game over */
    print_at(YOFF+ROWS/2,   XOFF+COLS/2-4, "GAME OVER!", VGA_LIGHT_RED);
    print_at(YOFF+ROWS/2+1, XOFF+COLS/2-7, "Cualquier tecla...", VGA_WHITE);
    keyboard_getchar_wait();
    vga_clear();
}
