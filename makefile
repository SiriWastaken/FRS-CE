NAME = FRS-CE
DESCRIPTION = "FRS-CE REBUILT Simulator"
COMPRESSED = NO
ARCHIVED = YES

FOLDERS = -Isrc/app -Isrc/draw -Isrc/engine -Isrc/rebuilt
CFLAGS = -Wall -Wextra -O2 $(FOLDERS)

include $(shell cedev-config --makefile)

# Only what runs every frame is worth compiling for speed. The rest is compiled for size.
SMALL = src/app/menu.c src/app/settings.c src/draw/render.c src/draw/render_bars.c src/rebuilt/robots.c src/rebuilt/field.c src/engine/timing.c
$(SMALL:%=obj/%.bc): CFLAGS += -Oz

# Runs the hardware-free modules on the host computer.
HOST_CC = cc -std=c11 -Wall -Wextra -Werror $(FOLDERS)
SIM = $(wildcard src/engine/*.c src/rebuilt/*.c)
FIELD_DRAWING = $(wildcard src/draw/render_*.c)
.PHONY: check
check:
	@mkdir -p obj
	$(HOST_CC) tests/test_menu.c src/app/menu.c $(SIM) -o obj/test_menu && obj/test_menu
	$(HOST_CC) tests/test_field.c $(SIM) -o obj/test_field && obj/test_field
	$(HOST_CC) tests/test_sim.c $(SIM) -lm -o obj/test_sim && obj/test_sim
	$(HOST_CC) tests/test_robots.c $(SIM) -o obj/test_robots && obj/test_robots
	@mkdir -p obj/scratch
	$(foreach f,$(FIELD_DRAWING),$(HOST_CC) -O2 -Itests/host -include tests/host/scratch.h -c $(f) -o obj/scratch/$(notdir $(f:.c=.o)) &&) true
	$(HOST_CC) -O2 -Itests/host tests/test_render.c $(FIELD_DRAWING) $(patsubst %.c,obj/scratch/%.o,$(notdir $(FIELD_DRAWING))) src/draw/draw.c $(SIM) -o obj/test_render && obj/test_render
