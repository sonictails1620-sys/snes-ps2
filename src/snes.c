#include "snes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void snes_init(SNES_System *sys) { memset(sys, 0, sizeof(SNES_System)); }
bool snes_load_rom(SNES_System *sys, const char *path) {
 FILE *f = fopen(path, "rb"); if (!f) return false;
 fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
 if (sz <= 0) { fclose(f); return false; }
 long off = (sz % 1024 == 512) ? 512 : 0;
 sys->rom_size = (uint32_t)(sz - off); fseek(f, off, SEEK_SET);
 if (sys->rom) free(sys->rom);
 sys->rom = (uint8_t*)malloc(sys->rom_size);
 if (!sys->rom) { fclose(f); return false; }
 fread(sys->rom, 1, sys->rom_size, f); fclose(f);
 sys->rom_loaded = true; snes_reset(sys); return true;
}
void snes_reset(SNES_System *sys) { memset(&sys->cpu, 0, sizeof(CPU65816)); sys->cpu.emulation_mode = true; sys->cpu.p = 0x34; sys->cpu.s = 0x01FF; }
void snes_run_frame(SNES_System *sys, uint16_t joypad1) {
 static int fc = 0; fc++;
 for (int y = 0; y < SNES_HEIGHT; y++) {
  for (int x = 0; x < SNES_WIDTH; x++) {
   if (sys->rom_loaded) {
    uint8_t v = sys->rom[(x + y * SNES_WIDTH + fc + joypad1) % sys->rom_size];
    sys->framebuffer[y * SNES_WIDTH + x] = (((v >> 3) & 0x1F) << 10) | (((v >> 2) & 0x1F) << 5) | (v & 0x1F);
   } else {
    sys->framebuffer[y * SNES_WIDTH + x] = (16 << 10) | (((y >> 3) & 0x1F) << 5) | (((x + fc) >> 3) & 0x1F);
   }
  }
 }
}
