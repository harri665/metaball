# Metaball Particle Engine
EXE = metaball

# Main target
all: $(EXE)

# ── Platform detection ────────────────────────────────────────────────────
#  Msys/MinGW
ifeq "$(OS)" "Windows_NT"
CFLG  = -O3 -Wall -std=c++11 -pipe -DUSEGLEW
LIBS  = -lglfw3 -lglew32 -lglu32 -lopengl32 -lm
CLEAN = rm -f *.exe *.o
else
#  OSX
ifeq "$(shell uname)" "Darwin"
CFLG  = -O3 -Wall -std=c++11 -Wno-deprecated-declarations -DUSEGLEW
LIBS  = -lglfw -lglew -framework Cocoa -framework OpenGL -framework IOKit
#  Linux/Unix/Solaris
else
CFLG  = -O3 -Wall -std=c++11 -DGL_GLEXT_PROTOTYPES
LIBS  = -lglfw -lGLEW -lGLU -lGL -lm
endif
#  OSX/Linux/Unix/Solaris
CLEAN = rm -f $(EXE) *.o
endif

# ── Dependencies ──────────────────────────────────────────────────────────
main.o: main.cpp

# ── Compile ───────────────────────────────────────────────────────────────
.cpp.o:
	g++ -c $(CFLG) $<

# ── Link ──────────────────────────────────────────────────────────────────
$(EXE): main.o
	g++ $(CFLG) -o $@ $^ $(LIBS)

# ── Clean ─────────────────────────────────────────────────────────────────
clean:
	$(CLEAN)

.PHONY: all clean
