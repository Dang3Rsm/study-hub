CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -pthread
SRC := $(wildcard *.c)
BIN := $(SRC:.c=)
all: $(BIN)
%: %.c
	$(CC) $(CFLAGS) $< -o $@
run: all
	@for b in $(BIN); do echo "===== $$b"; ./$$b; done
clean:
	rm -f $(BIN)
.PHONY: all run clean
