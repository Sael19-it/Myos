#ifndef MOUSE_H
#define MOUSE_H

void mouse_init();
void mouse_process_byte(unsigned char data);
int  mouse_get_x();
int  mouse_get_y();
int  mouse_get_buttons();

#endif
