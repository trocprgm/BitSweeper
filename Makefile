CC = gcc
# CFLAGS = -g -fsanitize=address
CFLAGS = 
DFLAGS = -DDEBUG
DEPS = ANSIescape.h

# LOG => build.log 2>$1
LOG = &> build.log

all: main $(DEPS) 

main:
	$(CC) $(CFLAGS) main.c -o bitsweeper &> build.log

log: 
	-$(CC) $(CFLAGS) main.c -o bitsweeper &> build.log
	clear
	cat build.log | xclip -sel c
	bat build.log

clog: log
	cat build.log | xclip -sel c

x: main
	./bitsweeper

bear: all
	bear -- make

debug: $(DEPS)
	$(CC) $(DFLAGS) main.c -o bitsweeper $(LOG)
	./bitsweeper
	clear

