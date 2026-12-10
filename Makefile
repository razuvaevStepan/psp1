TARGET = PulseShift
OBJS = src/main.o src/core.o src/gfx.o src/audio.o
INCDIR = include
CFLAGS = -O2 -G0 -Wall -Wextra -std=gnu99
ifeq ($(DEBUG),1)
CFLAGS = -O0 -g -G0 -Wall -Wextra -std=gnu99
endif
ASFLAGS = $(CFLAGS)
LIBS = -lpspgu -lpspaudio -lpsppower -lm
BUILD_PRX = 1
PSP_FW_VERSION = 660
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PulseShift
PSP_EBOOT_ICON = assets/ICON0.PNG
PSP_EBOOT_PIC1 = assets/PIC1.PNG
PSPSDK := $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
.PHONY: package
package: EBOOT.PBP
	sh tools/package.sh
