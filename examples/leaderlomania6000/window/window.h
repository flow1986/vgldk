#ifndef WINDOW_H
#define WINDOW_H

typedef unsigned char u8;
typedef unsigned int u16;

/* One small function per bank; probe1 also calls into bank 2. */
u16 probe1(u16 x) __banked;
u16 probe2(u16 x) __banked;
u16 probe3(u16 x) __banked;

#endif
