TARGET = test
CC = gcc
CFLAGS = -O2 -g -Wall -Wextra -Wundef -std=gnu99 -I../../motor

.PHONY: default all clean run

default: $(TARGET)
all: default

$(TARGET): main.c ../../motor/foc_low_side_comp.h
	$(CC) $(CFLAGS) $< -lm -o $@

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)
