CC ?= gcc
CFLAGS ?= -std=c17 -Wall -Wextra -O2
SRC = game/src/main.c

ifeq ($(OS),Windows_NT)
    RAYLIB_PATH ?= C:/raylib/raylib/src
    TARGET = game.exe
    INCLUDES = -I$(RAYLIB_PATH)
    LIBS = $(RAYLIB_PATH)/libraylib.a -lopengl32 -lgdi32 -lwinmm
else
    TARGET = game
    INCLUDES =
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(INCLUDES) $(LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
