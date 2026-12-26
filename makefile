# make                    builds every game into bin/
# make GAME=crescendo     builds one
# make check [GAME=...]   tests on the host computer, without a calculator
# Add -j to do all games at once.
GAMES = $(filter-out README.md,$(notdir $(wildcard games/*)))

ifeq ($(GAME),)

.PHONY: all check clean $(GAMES) $(GAMES:%=check-%)
all: $(GAMES)
$(GAMES):
	@$(MAKE) --no-print-directory GAME=$@
check: $(GAMES:%=check-%)
$(GAMES:%=check-%):
	@$(MAKE) --no-print-directory GAME=$(@:check-%=%) check
clean:
	rm -rf obj bin

else

# Sets NAME, the name on the calculator (at most 8 capital letters and digits), TARGET, the file name, and DESCRIPTION.
# STEPS, the physics steps a second and so the most frames a second, is 16 unless it is set too. Run make clean after changing it.
include games/$(GAME)/game.mk
COMPRESSED = NO
ARCHIVED = YES
OBJDIR = obj/$(GAME)
GAME_SOURCES = $(wildcard games/$(GAME)/*.c)
EXTRA_C_SOURCES = $(GAME_SOURCES)

FOLDERS = -Isrc/app -Isrc/draw -Isrc/engine -Igames/$(GAME) $(STEPS:%=-DSIM_STEPS_PER_SECOND=%)
# Keep -Oz: at -O1 and -O2 this compiler loses the stack in render_field_begin and the program crashes as it opens.
CFLAGS = -Wall -Wextra -Oz $(FOLDERS)

include $(shell cedev-config --makefile)

HOST_CC = cc -std=c11 -Wall -Wextra -Werror -Itests/host $(FOLDERS)
HOST = obj/$(GAME)/host
DRAWING = $(wildcard src/draw/render_*.c games/$(GAME)/draw_*.c)
MODULES = $(wildcard src/engine/*.c) src/app/menu.c $(filter-out games/$(GAME)/draw_%,$(GAME_SOURCES))
# The shared tests run for every game, then the game's own.
TESTS = tests/test_menu.c tests/test_view.c tests/test_scores.c tests/test_engine.c $(wildcard games/$(GAME)/tests/test_*.c)
.PHONY: check
check:
	@echo "== $(GAME)"
	@mkdir -p $(HOST)
	@$(foreach t,$(TESTS),$(HOST_CC) $(t) $(MODULES) -lm -o $(HOST)/$(notdir $(t:.c=)) && $(HOST)/$(notdir $(t:.c=)) &&) true
	@$(foreach f,$(DRAWING),$(HOST_CC) -O2 -include tests/host/scratch.h -c $(f) -o $(HOST)/$(notdir $(f:.c=.o)) &&) true
	@$(HOST_CC) -O2 $(addprefix -include ,$(wildcard games/$(GAME)/tests/render.h)) tests/test_render.c $(DRAWING) $(patsubst %.c,$(HOST)/%.o,$(notdir $(DRAWING))) src/draw/draw.c $(MODULES) -o $(HOST)/test_render && $(HOST)/test_render

endif
