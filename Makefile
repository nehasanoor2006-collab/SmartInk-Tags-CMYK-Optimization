# SmartInk Tags - CMY/CMYK Ink Optimization + ML + 3D + RL
# Makefile for MinGW GCC on Windows

CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude
LDFLAGS = -Llib -lfreeglut -lopengl32 -lglu32 -lm
TARGET = smartink_tags.exe

SRCS = main.c dashboard.c optimization.c color_conversion.c ml_classifier.c rl_optimizer.c sim3d.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET)

clean:
	del /Q $(OBJS) $(TARGET) 2>nul || rm -f $(OBJS) $(TARGET)

.PHONY: all run clean
