CC ?= gcc
CFLAGS ?= -O2 -Wall

ifeq ($(OS),Windows_NT)
    TARGET = gh-bot-radar.exe
    LDFLAGS = -lwinhttp
else
    TARGET = gh-bot-radar
    LDFLAGS =
endif

all: $(TARGET)

$(TARGET): gh_bot_radar.c
	$(CC) $(CFLAGS) gh_bot_radar.c $(LDFLAGS) -o $(TARGET)

test: $(TARGET)
	./$(TARGET) --self-test

clean:
	rm -f gh-bot-radar gh-bot-radar.exe *.watchlist.db

