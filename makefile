NAME = FRS-CE
DESCRIPTION = "FRS-CE REBUILT Simulator"
COMPRESSED = NO
ARCHIVED = NO

FOLDERS = -Isrc/app -Isrc/draw -Isrc/engine -Isrc/rebuilt
CFLAGS = -Wall -Wextra -O2 $(FOLDERS)

include $(shell cedev-config --makefile)

# Runs the hardware-free modules on the host computer.
HOST_CC = cc -std=c11 -Wall -Wextra -Werror $(FOLDERS)
SIM = $(wildcard src/engine/*.c src/rebuilt/*.c)
.PHONY: check
check:
	@mkdir -p obj
	$(HOST_CC) tests/test_menu.c src/app/menu.c $(SIM) -o obj/test_menu && obj/test_menu
	$(HOST_CC) tests/test_field.c $(SIM) -o obj/test_field && obj/test_field
	$(HOST_CC) tests/test_sim.c $(SIM) -lm -o obj/test_sim && obj/test_sim
	$(HOST_CC) tests/test_robots.c $(SIM) -o obj/test_robots && obj/test_robots
	$(HOST_CC) -O2 -Itests/host tests/test_render.c src/draw/render_field.c src/draw/draw.c $(SIM) -o obj/test_render && obj/test_render
