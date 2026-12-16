CC		= gcc
CFLAGS	= -Wall -Wextra -Wpedantic -O2
LDFLAGS = -lcurl
TARGET	= netpulse-agent
SRC		= scanner.c

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)