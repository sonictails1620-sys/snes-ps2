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
extern unsigned char usbhdfsd_irx[]; extern unsigned int size_usbhdfsd_irx;
static char padBuf[256] __attribute__((aligned(64)));
static SNES_System snes;
static void init_iop(void) {
 SifInitRpc(0); while (!SifIopReset("", 0)) {}; while (!SifIopSync()) {};
 SifInitRpc(0); sbv_patch_enable_lmb(); sbv_patch_disable_prefix_check();
 SifExecModuleBuffer(freesio2_irx, size_freesio2_irx, 0, NULL, NULL);
 SifExecModuleBuffer(freepad_irx, size_freepad_irx, 0, NULL, NULL);
 SifExecModuleBuffer(usbd_irx, size_usbd_irx, 0, NULL, NULL);
 SifExecModuleBuffer(usbhdfsd_irx, size_usbhdfsd_irx, 0, NULL, NULL);
}
static void load_first_rom(void) {
 DIR *d = opendir("mass:/SNES"); if (!d) d = opendir("mass:/"); if (!d) return;
 struct dirent *e; char p[512];
 while ((e = readdir(d)) != NULL) {
  const char *ext = strrchr(e->d_name, '.');
  if (ext && (strcasecmp(ext, ".smc") == 0 || strcasecmp(ext, ".sfc") == 0)) {
   snprintf(p, sizeof(p), "mass:/SNES/%s", e->d_name);
   if (!snes_load_rom(&snes, p)) { snprintf(p, sizeof(p), "mass:/%s", e->d_name); snes_load_rom(&snes, p); }
   break;
  }
 }
 closedir(d);
}
int main(int argc, char *argv[]) {
 init_iop(); padInit(0); padPortOpen(0, 0, padBuf);
 dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF);
 GSGLOBAL *gs = gsKit_init_global();
 gs->Mode = GS_MODE_NTSC; gs->Interlace = GS_INTERLACED; gs->Field = GS_FIELD;
 gs->Width = 640; gs->Height = 448; gs->PSM = GS_PSM_CT16; gs->PSMZ = GS_PSMZ_16S;
 gs->ZBuffering = GS_SETTING_OFF; gs->DoubleBuffering = GS_SETTING_ON;
 gsKit_init_screen(gs); gsKit_mode_switch(gs, GS_ONESHOT);
 GSTEXTURE tex; memset(&tex, 0, sizeof(GSTEXTURE));
 tex.Width = SNES_WIDTH; tex.Height = SNES_HEIGHT; tex.PSM = GS_PSM_CT16; tex.Filter = GS_FILTER_NEAREST;
 tex.Mem = memalign(128, SNES_WIDTH * SNES_HEIGHT * 2);
 snes_init(&snes); for (int i = 0; i < 60; i++) gsKit_vsync_wait(); load_first_rom();
 struct padButtonStatus btn; u64 blk = GS_SETREG_RGBAQ(0, 0, 0, 0x80, 0);
 while (1) {
  uint16_t j1 = 0;
  if (padGetState(0, 0) == PAD_STATE_STABLE && padRead(0, 0, &btn) != 0) j1 = 0xFFFF ^ btn.btns;
  snes_run_frame(&snes, j1);
  memcpy(tex.Mem, snes.framebuffer, SNES_WIDTH * SNES_HEIGHT * 2);
  gsKit_texture_upload(gs, &tex); gsKit_clear(gs, blk);
  gsKit_prim_sprite_texture(gs, &tex, 0, 0, 0, 0, 640, 448, SNES_WIDTH, SNES_HEIGHT, 1, GS_SETREG_RGBAQ(0x80, 0x80, 0x80, 0x80, 0));
  gsKit_queue_exec(gs); gsKit_sync_flip(gs);
 }
 return 0;
}
