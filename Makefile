CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iinclude
LDFLAGS = -Llib -lfreeglut -lopengl32 -lglu32 -lm
TARGET = smartink_tags.exe

APP_SOURCES = src/main.c src/dashboard.c src/navigation.c src/printer_input.c \
              src/optimization.c src/color_conversion.c src/ml_classifier.c \
              src/rl_optimizer.c src/sim3d.c
APP_HEADERS = include/dashboard.h include/navigation.h include/printer_input.h \
              include/optimization.h include/color_conversion.h \
              include/ml_classifier.h include/rl_optimizer.h include/sim3d.h
TEST_TARGETS = tests/test_navigation.exe tests/test_printer_input.exe \
               tests/test_optimization.exe tests/test_ml_rl.exe tests/test_sim3d.exe

all: $(TARGET)

$(TARGET): $(APP_SOURCES) $(APP_HEADERS)
	$(CC) $(CFLAGS) $(APP_SOURCES) -o $@ $(LDFLAGS)

tests/test_navigation.exe: tests/test_navigation.c src/navigation.c include/navigation.h
	$(CC) $(CFLAGS) $< src/navigation.c -o $@

tests/test_printer_input.exe: tests/test_printer_input.c src/printer_input.c include/printer_input.h
	$(CC) $(CFLAGS) $< src/printer_input.c -o $@

tests/test_optimization.exe: tests/test_optimization.c src/optimization.c src/color_conversion.c
	$(CC) $(CFLAGS) $^ -o $@

tests/test_ml_rl.exe: tests/test_ml_rl.c src/ml_classifier.c src/rl_optimizer.c src/color_conversion.c
	$(CC) $(CFLAGS) $^ -o $@ -lm

tests/test_sim3d.exe: tests/test_sim3d.c src/sim3d.c src/color_conversion.c
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

test: $(TEST_TARGETS)
	./tests/test_navigation.exe
	./tests/test_printer_input.exe
	./tests/test_optimization.exe
	./tests/test_ml_rl.exe
	./tests/test_sim3d.exe

run: $(TARGET)
	./$(TARGET)

clean:
	del /Q $(TARGET) $(TEST_TARGETS) 2>nul || rm -f $(TARGET) $(TEST_TARGETS)

.PHONY: all test run clean
