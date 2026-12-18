CC := gcc
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -g -O0
SANFLAGS := -fsanitize=address,undefined -fno-omit-frame-pointer

TARGET := ring_demo
OBJS := main.o ring_buffer.o

.PHONY: all clean sanitize

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $^ -o $@

main.o: main.c ring_buffer.h
	$(CC) $(CFLAGS) -c $< -o $@

ring_buffer.o: ring_buffer.c ring_buffer.h
	$(CC) $(CFLAGS) -c $< -o $@

sanitize: main.c ring_buffer.c ring_buffer.h
	$(CC) $(CFLAGS) $(SANFLAGS) main.c ring_buffer.c -o ring_san

clean:
	rm -f $(OBJS) $(TARGET) ring_san
