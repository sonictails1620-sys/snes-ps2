EE_BIN = SNES_PS2.ELF
SRCS = $(wildcard src/*.c)
EE_OBJS = $(SRCS:.c=.o) freesio2_irx.o freepad_irx.o usbd_irx.o usbhdfsd_irx.o
EE_CFLAGS += -O3 -ffast-math
EE_INCS = -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include -I$(GSKIT)/include -Isrc
EE_LDFLAGS = -L$(PS2SDK)/ee/lib -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpad -lpatches -lc -lkernel
all: $(EE_BIN)
freesio2_irx.o:
	bin2c $(PS2SDK)/iop/irx/freesio2.irx freesio2_irx.c freesio2_irx
	$(EE_CC) $(EE_CFLAGS) -c freesio2_irx.c -o $@
freepad_irx.o:
	bin2c $(PS2SDK)/iop/irx/freepad.irx freepad_irx.c freepad_irx
	$(EE_CC) $(EE_CFLAGS) -c freepad_irx.c -o $@
usbd_irx.o:
	bin2c $(PS2SDK)/iop/irx/usbd.irx usbd_irx.c usbd_irx
	$(EE_CC) $(EE_CFLAGS) -c usbd_irx.c -o $@
usbhdfsd_irx.o:
	bin2c $(PS2SDK)/iop/irx/usbhdfsd.irx usbhdfsd_irx.c usbhdfsd_irx
	$(EE_CC) $(EE_CFLAGS) -c usbhdfsd_irx.c -o $@
clean:
	rm -f $(EE_BIN) $(EE_OBJS) *_irx.c
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
