#ifndef LCD_H
#define LCD_H
#include"types.h"
void init_LCD(void);
void write_LCD(u8);
void cmd_LCD(u8);
void char_LCD(u8);
void str_LCD(u8 *ptr);
void u32_LCD(u32);
void f32_LCD(f32);
void setcursor_LCD(u8 row,u8 col);
#endif
