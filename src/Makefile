CC      = gcc
CFLAGS  = -Wall -Wextra -g
SRC     = $(wildcard *.c)
OBJ     = $(SRC:%.c=bin/%.o)
TARGET  = download

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

bin/%.o: %.c | bin
	$(CC) $(CFLAGS) -c -o $@ $<

bin:
	mkdir -p bin

clean:
	rm -rf bin $(TARGET)
