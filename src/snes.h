#ifndef SNES_H
#define SNES_H
#include <stdint.h>
#include <stdbool.h>
#define SNES_WIDTH 256
#define SNES_HEIGHT 224
typedef struct { uint16_t a,x,y,s,d,pc; uint8_t dbr,pbr,p; bool emulation_mode; } CPU65816;
typedef struct { uint8_t *rom; uint32_t rom_size; uint8_t wram[131072]; uint8_t vram[65536]; uint16_t cgram[256]; uint16_t framebuffer[SNES_WIDTH*SNES_HEIGHT]; CPU65816 cpu; bool rom_loaded; bool is_hirom; } SNES_System;
void snes_init(SNES_System *sys);
bool snes_load_rom(SNES_System *sys, const char *path);
void snes_reset(SNES_System *sys);
void snes_run_frame(SNES_System *sys, uint16_t joypad1);
#endif
