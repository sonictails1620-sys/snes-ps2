#include <kernel.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <iopcontrol.h>
#include <sbv_patches.h>
#include <libpad.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <gsKit.h>
#include <dmaKit.h>
#include "snes.h"

extern unsigned char freesio2_irx[]; extern unsigned int size_freesio2_irx;
extern unsigned char freepad_irx[]; extern unsigned int size_freepad_irx;
extern unsigned char usbd_irx[]; extern unsigned int size_usbd_irx;
extern unsigned char bdm_irx[]; extern unsigned int size_bdm_irx;
extern unsigned char bdmfs_fatfs_irx[]; extern unsigned int size_bdmfs_fatfs_irx;
extern unsigned char usbmass_bd_irx[]; extern unsigned int size_usbmass_bd_irx;
extern unsigned char mx4sio_bd_irx[]; extern unsigned int size_mx4sio_bd_irx;
#include <libcdvd.h>

static char padBuf[256] __attribute__((aligned(64)));
static Snes *snes = NULL;
static uint8_t frameBuf[512 * 480 * 4];
static uint16_t screen16[256 * 224];

#define MAX_ROMS 128
static char rom_names[MAX_ROMS][128];
static char rom_paths[MAX_ROMS][256];
static int rom_count = 0;
static int sel_idx = 0;
static bool in_game = false;

static const uint8_t font8x8[96][8] = {
 {0,0,0,0,0,0,0,0},{24,24,24,24,24,0,24,0},{108,108,108,0,0,0,0,0},{108,108,254,108,254,108,108,0},
 {24,62,96,60,6,124,24,0},{0,198,204,24,48,102,198,0},{56,108,56,118,220,204,118,0},{24,24,48,0,0,0,0,0},
 {12,24,48,48,48,24,12,0},{48,24,12,12,12,24,48,0},{0,102,60,255,60,102,0,0},{0,24,24,126,24,24,0,0},
 {0,0,0,0,0,24,24,48},{0,0,0,126,0,0,0,0},{0,0,0,0,0,24,24,0},{6,12,24,48,96,192,128,0},
 {124,198,206,222,246,230,124,0},{48,112,48,48,48,48,252,0},{120,204,12,56,96,204,252,0},{120,204,12,56,12,204,120,0},
 {28,60,108,204,254,12,30,0},{252,192,248,12,12,204,120,0},{56,96,192,248,204,204,120,0},{252,204,12,24,48,48,48,0},
 {120,204,204,120,204,204,120,0},{120,204,204,124,12,24,112,0},{0,24,24,0,0,24,24,0},{0,24,24,0,0,24,24,48},
 {24,48,96,192,96,48,24,0},{0,0,126,0,0,126,0,0},{96,48,24,12,24,48,96,0},{120,204,12,24,24,0,24,0},
 {124,198,222,222,222,192,120,0},{48,120,204,204,252,204,204,0},{252,102,102,124,102,102,252,0},{60,102,192,192,192,102,60,0},
 {248,108,102,102,102,108,248,0},{254,98,104,120,104,98,254,0},{254,98,104,120,104,96,240,0},{60,102,192,192,206,102,62,0},
 {204,204,204,252,204,204,204,0},{120,48,48,48,48,48,120,0},{30,12,12,12,204,204,120,0},{230,102,108,120,108,102,230,0},
 {240,96,96,96,98,102,254,0},{198,238,254,254,214,198,198,0},{198,230,246,222,206,198,198,0},{56,108,198,198,198,108,56,0},
 {252,102,102,124,96,96,240,0},{120,204,204,204,220,120,28,0},{252,102,102,124,108,102,230,0},{120,204,224,112,28,204,120,0},
 {252,180,48,48,48,48,120,0},{204,204,204,204,204,204,252,0},{204,204,204,204,204,120,48,0},{198,198,198,214,254,238,198,0},
 {198,198,108,56,108,198,198,0},{204,204,204,120,48,48,120,0},{254,198,140,24,50,102,254,0},{120,96,96,96,96,96,120,0},
 {192,96,48,24,12,6,2,0},{120,24,24,24,24,24,120,0},{16,56,108,198,0,0,0,0},{0,0,0,0,0,0,0,255},
 {48,48,24,0,0,0,0,0},{0,0,120,12,124,204,118,0},{224,96,96,124,102,102,220,0},{0,0,120,204,192,204,120,0},
 {28,12,12,124,204,204,118,0},{0,0,120,204,252,192,120,0},{56,108,96,240,96,96,240,0},{0,0,118,204,204,124,12,248},
 {224,96,108,118,102,102,230,0},{48,0,112,48,48,48,120,0},{12,0,12,12,12,204,204,120},{224,96,102,108,120,108,230,0},
 {112,48,48,48,48,48,120,0},{0,0,204,254,254,214,198,0},{0,0,248,204,204,204,204,0},{0,0,120,204,204,204,120,0},
 {0,0,220,102,102,124,96,240},{0,0,118,204,204,124,12,30},{0,0,220,118,102,96,240,0},{0,0,124,192,120,12,248,0},
 {16,48,124,48,48,52,24,0},{0,0,204,204,204,204,118,0},{0,0,204,204,204,120,48,0},{0,0,198,214,254,254,108,0},
 {0,0,198,108,56,108,198,0},{0,0,204,204,204,124,12,248},{0,0,252,152,48,100,252,0},{28,48,48,224,48,48,28,0},
 {24,24,24,0,24,24,24,0},{224,48,48,28,48,48,224,0},{118,220,0,0,0,0,0,0},{0,0,0,0,0,0,0,0}
};

static void draw_char(int x, int y, char c, uint16_t color) {
 if (c < 32 || c > 127) c = '?';
 const uint8_t *g = font8x8[c - 32];
 for (int r = 0; r < 8; r++) {
  if (y + r >= 224) break;
  for (int col = 0; col < 8; col++) {
   if (x + col >= 256) break;
   if (g[r] & (0x80 >> col)) screen16[(y + r) * 256 + (x + col)] = color;
  }
 }
}

static void draw_text(int x, int y, const char *s, uint16_t color) {
 while (*s && x < 248) { draw_char(x, y, *s++, color); x += 8; }
}

static void init_iop(void) {
 SifInitRpc(0); while (!SifIopReset("", 0)) {}; while (!SifIopSync()) {};
 SifInitRpc(0); sbv_patch_enable_lmb(); sbv_patch_disable_prefix_check();
 SifExecModuleBuffer(freesio2_irx, size_freesio2_irx, 0, NULL, NULL);
 SifExecModuleBuffer(freepad_irx, size_freepad_irx, 0, NULL, NULL);
 SifExecModuleBuffer(usbd_irx, size_usbd_irx, 0, NULL, NULL);
 SifExecModuleBuffer(bdm_irx, size_bdm_irx, 0, NULL, NULL);
 SifExecModuleBuffer(bdmfs_fatfs_irx, size_bdmfs_fatfs_irx, 0, NULL, NULL);
 SifExecModuleBuffer(usbmass_bd_irx, size_usbmass_bd_irx, 0, NULL, NULL);
 SifExecModuleBuffer(mx4sio_bd_irx, size_mx4sio_bd_irx, 0, NULL, NULL);
 sceCdInit(SCECdINoD);
}

static void scan_dir(const char *base) {
 DIR *d = opendir(base);
 if (!d) return;
 struct dirent *e;
 while ((e = readdir(d)) != NULL && rom_count < MAX_ROMS) {
  const char *ext = strrchr(e->d_name, '.');
  if (ext && (strcasecmp(ext, ".smc") == 0 || strcasecmp(ext, ".sfc") == 0)) {
   strncpy(rom_names[rom_count], e->d_name, 127);
   rom_names[rom_count][127] = 0;
   snprintf(rom_paths[rom_count], 255, "%s/%s", base, e->d_name);
   rom_count++;
  }
 }
 closedir(d);
}

static void scan_all_roms(void) {
 rom_count = 0; sel_idx = 0;
 scan_dir("mass0:/SNES"); scan_dir("mass0:"); scan_dir("mass1:/SNES"); scan_dir("mass1:"); scan_dir("cdfs:/SNES"); scan_dir("cdfs:"); scan_dir("mc0:/SNES");
}

static bool start_rom(const char *path) {
 FILE *f = fopen(path, "rb");
 if (!f) return false;
 fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
 if (sz <= 0) { fclose(f); return false; }
 uint8_t *data = (uint8_t*)malloc(sz);
 if (!data) { fclose(f); return false; }
 fread(data, 1, sz, f); fclose(f);
 if (snes) snes_free(snes);
 snes = snes_init();
 bool ok = snes_loadRom(snes, data, (int)sz);
 free(data);
 if (ok) { snes_reset(snes, true); in_game = true; }
 return ok;
}

static void update_snes_input(uint16_t ps2_btns) {
 static const struct { uint16_t ps2; int snes_bit; } map[] = {
  {PAD_CROSS, 0}, {PAD_SQUARE, 1}, {PAD_SELECT, 2}, {PAD_START, 3},
  {PAD_UP, 4}, {PAD_DOWN, 5}, {PAD_LEFT, 6}, {PAD_RIGHT, 7},
  {PAD_CIRCLE, 8}, {PAD_TRIANGLE, 9}, {PAD_L1, 10}, {PAD_R1, 11}
 };
 for (int i = 0; i < 12; i++) {
  if (ps2_btns & map[i].ps2) snes_setButtonState(snes, 1, map[i].snes_bit, true);
  else snes_setButtonState(snes, 1, map[i].snes_bit, false);
 }
}

int main(int argc, char *argv[]) {
 init_iop(); padInit(0); padPortOpen(0, 0, padBuf);
 dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *gs = gsKit_init_global();
 gs->Mode = GS_MODE_NTSC; gs->Interlace = GS_NONINTERLACED; gs->Field = GS_FRAME;
 gs->Width = 256; gs->Height = 224; gs->PSM = GS_PSM_CT16; gs->PSMZ = GS_PSMZ_16S;
 gs->ZBuffering = GS_SETTING_OFF; gs->DoubleBuffering = GS_SETTING_OFF;
 gsKit_init_screen(gs); gsKit_mode_switch(gs, GS_PERSISTENT);
 GSTEXTURE tex; memset(&tex, 0, sizeof(GSTEXTURE));
 tex.Width = 256; tex.Height = 224; tex.PSM = GS_PSM_CT16; tex.Filter = GS_FILTER_NEAREST;
 tex.Mem = memalign(128, 256 * 224 * 2);

 for (int i = 0; i < 60; i++) gsKit_vsync_wait();
 scan_all_roms();

 struct padButtonStatus btn; uint16_t prev_btns = 0;
 u64 blk = GS_SETREG_RGBAQ(0, 0, 0, 0x80, 0);

 while (1) {
  uint16_t btns = 0;
  if (padGetState(0, 0) == PAD_STATE_STABLE && padRead(0, 0, &btn) != 0) btns = 0xFFFF ^ btn.btns;
  uint16_t pressed = btns & ~prev_btns;
  prev_btns = btns;

  if (!in_game) {
   memset(screen16, 0, sizeof(screen16));
   for (int x = 0; x < 256; x++) for (int y = 0; y < 22; y++) screen16[y * 256 + x] = (18 << 10) | (6 << 5) | 6;
   draw_text(8, 7, "SNES-PS2 EMULATOR v1.0", 0x7FFF);
   if (rom_count == 0) {
    draw_text(8, 48, "NO SE HALLARON ROMS", 0x03FF);
    draw_text(8, 64, "PON .SMC/.SFC EN:", 0x7FFF);
    draw_text(8, 76, "mass:/SNES/ O mass:/", 0x7FE0);
    draw_text(8, 104, "[TRIANGULO] REESCANEAR", 0x03E0);
    if (pressed & PAD_TRIANGLE) scan_all_roms();
   } else {
    if (pressed & PAD_UP) sel_idx = (sel_idx - 1 + rom_count) % rom_count;
    if (pressed & PAD_DOWN) sel_idx = (sel_idx + 1) % rom_count;
    if (pressed & PAD_TRIANGLE) scan_all_roms();
    if (pressed & PAD_CROSS) start_rom(rom_paths[sel_idx]);
    int start = (sel_idx > 14) ? sel_idx - 14 : 0;
    for (int i = 0; i < 16 && (start + i) < rom_count; i++) {
     int idx = start + i;
     int y = 32 + i * 11;
     if (idx == sel_idx) {
      for (int x = 4; x < 252; x++) for (int r = -1; r < 9; r++) screen16[(y + r) * 256 + x] = (24 << 10) | (10 << 5) | 4;
      draw_text(8, y, ">", 0x03FF);
     }
     char line[30]; strncpy(line, rom_names[idx], 28); line[28] = 0;
     draw_text(18, y, line, idx == sel_idx ? 0x03FF : 0x7FFF);
    }
    draw_text(8, 212, "[X] JUGAR  [TRI] ESCANEAR", 0x5EF7);
   }
  } else {
   if ((btns & (PAD_L1 | PAD_R1 | PAD_START | PAD_SELECT)) == (PAD_L1 | PAD_R1 | PAD_START | PAD_SELECT)) {
    in_game = false;
   } else {
    update_snes_input(btns);
    snes_runFrame(snes);
    snes_setPixels(snes, frameBuf);
    for (int y = 0; y < 224; y++) {
     const uint8_t *src = frameBuf + (y * 2) * (512 * 4);
     for (int x = 0; x < 256; x++) {
      const uint8_t *p = src + (x * 2) * 4;
      screen16[y * 256 + x] = ((p[0] >> 3) << 10) | ((p[1] >> 3) << 5) | (p[2] >> 3);
     }
    }
   }
  }

  memcpy(tex.Mem, screen16, 256 * 224 * 2);
  gsKit_texture_upload(gs, &tex); gsKit_prim_sprite_texture(gs, &tex, 0, 0, 0, 0, 256, 224, 256, 224, 1, GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0));
  gsKit_queue_exec(gs); gsKit_vsync_wait(); gsKit_queue_reset(gs->Os_Queue);
 }
 return 0;
}
