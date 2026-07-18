CC = gcc
CFLAGS = -Wall -std=c99
OBJS = main.o wordbank.o quiz.o game.o review.o stats.o utils.o
TARGET = word_warrior

# Windows 下加 .exe 后缀
ifeq ($(OS),Windows_NT)
    TARGET := word_warrior.exe
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $(OBJS) $(CFLAGS)

main.o: main.c wordbank.h quiz.h game.h review.h stats.h utils.h
	$(CC) -c main.c $(CFLAGS)

wordbank.o: wordbank.c wordbank.h utils.h
	$(CC) -c wordbank.c $(CFLAGS)

quiz.o: quiz.c quiz.h wordbank.h stats.h utils.h
	$(CC) -c quiz.c $(CFLAGS)

game.o: game.c game.h wordbank.h quiz.h utils.h
	$(CC) -c game.c $(CFLAGS)

review.o: review.c review.h wordbank.h utils.h
	$(CC) -c review.c $(CFLAGS)

stats.o: stats.c stats.h wordbank.h quiz.h utils.h
	$(CC) -c stats.c $(CFLAGS)

utils.o: utils.c utils.h
	$(CC) -c utils.c $(CFLAGS)

clean:
	del /Q *.o *.exe 2>nul || rm -f *.o $(TARGET)

.PHONY: all clean
