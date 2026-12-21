CC = gcc
CFLAGS = -std=c11 -Wall -Wextra
SRCS = src/main.c src/db.c src/ui.c src/member1.c src/member2.c src/member3.c src/member4.c
TARGET = btl_nhom9

all:
	$(CC) $(CFLAGS) $(SRCS) $$(mysql_config --cflags --libs) -o $(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
