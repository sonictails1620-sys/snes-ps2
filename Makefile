EE_BIN = SNES_PS2.ELF
SRCS = $(wildcard src/*.c)
EE_OBJS = $(SRCS:.c=.o) freesio2_irx.o freepad_irx.o bdm_irx.o bdmfs_fatfs_irx.o usbd_irx.o usbmass_bd_irx.o mx4sio_bd_irx.o
EE_CFLAGS += -O3 -ffast-math
EE_INCS = -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I$(GSKIT)/include -Isrc
EE_LDFLAGS = -L$(PS2SDK)/ee/lib -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpad -lcdvd -lpatches -lc -lkernel
all: $(EE_BIN)
freesio2_irx.o:
	bin2c $(PS2SDK)/iop/irx/freesio2.irx freesio2_irx.c freesio2_irx
	$(EE_CC) $(EE_CFLAGS) -c freesio2_irx.c -o $@
freepad_irx.o:
	bin2c $(PS2SDK)/iop/irx/freepad.irx freepad_irx.c freepad_irx
	$(EE_CC) $(EE_CFLAGS) -c freepad_irx.c -o $@
bdm_irx.o:
	bin2c $(PS2SDK)/iop/irx/bdm.irx bdm_irx.c bdm_irx
	$(EE_CC) $(EE_CFLAGS) -c bdm_irx.c -o $@
bdmfs_fatfs_irx.o:
	bin2c $(PS2SDK)/iop/irx/bdmfs_fatfs.irx bdmfs_fatfs_irx.c bdmfs_fatfs_irx
	$(EE_CC) $(EE_CFLAGS) -c bdmfs_fatfs_irx.c -o $@
usbd_irx.o:
	bin2c $(PS2SDK)/iop/irx/usbd.irx usbd_irx.c usbd_irx
	$(EE_CC) $(EE_CFLAGS) -c usbd_irx.c -o $@
usbmass_bd_irx.o:
	bin2c $(PS2SDK)/iop/irx/usbmass_bd.irx usbmass_bd_irx.c usbmass_bd_irx
	$(EE_CC) $(EE_CFLAGS) -c usbmass_bd_irx.c -o $@
mx4sio_bd_irx.o:
	bin2c $(PS2SDK)/iop/irx/mx4sio_bd.irx mx4sio_bd_irx.c mx4sio_bd_irx
	$(EE_CC) $(EE_CFLAGS) -c mx4sio_bd_irx.c -o $@
clean:
	rm -f $(EE_BIN) $(EE_OBJS) *_irx.c
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
