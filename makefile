CC = gcc
CFLAGS = -Wall -Wextra -std=c11
TARGET = stego
SRCS = main.c encode.c decode.c

all: $(TARGET)

$(TARGET): $(SRCS) stego.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

clean:
	rm -f $(TARGET)
