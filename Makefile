CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = mp3tag
OBJS = main.o mp3tag.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

main.o: main.c mp3tag.h
	$(CC) $(CFLAGS) -c main.c

mp3tag.o: mp3tag.c mp3tag.h
	$(CC) $(CFLAGS) -c mp3tag.c

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: all clean
