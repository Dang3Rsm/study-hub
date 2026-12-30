CC=gcc
CFLAGS=-O2 -Wall -pthread
SRCS=$(wildcard *.c)
BINS=$(SRCS:.c=)
all: $(BINS)
%: %.c ; $(CC) $(CFLAGS) $< -o $@ -lrt
clean: ; rm -f $(BINS)
