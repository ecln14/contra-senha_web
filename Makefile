CC = gcc
CFLAGS = -Wall -Icli-lib/include

# ---------------- versão de TERMINAL (a original) ----------------
LIB = cli-lib/src/screen.c cli-lib/src/keyboard.c cli-lib/src/timer.c
ARQUIVOS = main.c jogo.c regras.c matriz.c ranking.c $(LIB)
EXEC = contrasenha

# ---------------- versão com INTERFACE GRÁFICA (Raylib) ----------------
ARQUIVOS_GUI = main_gui.c interface.c jogo.c regras.c matriz.c ranking.c
EXEC_GUI = contrasenha_gui

ifeq ($(OS),Windows_NT)
  UNAME := Windows
else
  UNAME := $(shell uname -s)
endif
ifeq ($(wildcard raylib/src/libraylib.a),raylib/src/libraylib.a)
  RAYLIB_CFLAGS = -Iraylib/src
  RAYLIB_LIBS = raylib/src/libraylib.a
else
  RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib 2>/dev/null)
  RAYLIB_LIBS = $(shell pkg-config --libs raylib 2>/dev/null)
  ifeq ($(strip $(RAYLIB_LIBS)),)
    RAYLIB_LIBS = -lraylib
  endif
endif

ifeq ($(UNAME),Windows)
  SISTEMA_LIBS = -lopengl32 -lgdi32 -lwinmm
else ifeq ($(UNAME),Darwin)
  SISTEMA_LIBS = -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework AudioToolbox
else
  SISTEMA_LIBS = -lGL -lm -lpthread -ldl -lrt -lX11
endif

all:
	$(CC) $(CFLAGS) $(ARQUIVOS) -o $(EXEC)

run: all
	./$(EXEC)

gui:
	$(CC) -Wall $(RAYLIB_CFLAGS) $(ARQUIVOS_GUI) -o $(EXEC_GUI) $(RAYLIB_LIBS) $(SISTEMA_LIBS) -lm

run-gui: gui
	./$(EXEC_GUI)

raylib:
	git clone --depth 1 --branch 5.5 https://github.com/raysan5/raylib.git raylib
	$(MAKE) -C raylib/src PLATFORM=PLATFORM_DESKTOP

clean:
	rm -f $(EXEC) $(EXEC_GUI)

.PHONY: all run gui run-gui clean