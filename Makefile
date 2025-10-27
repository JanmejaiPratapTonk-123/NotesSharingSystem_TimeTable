CC = gcc
CFLAGS = -O2 -Wall
TARGET = notes_app

all: $(TARGET)

$(TARGET): notes.c
	$(CC) $(CFLAGS) -o $(TARGET) notes.c

clean:
	rm -f $(TARGET)
