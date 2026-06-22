# Build the vulnerable parser in two flavors:
#   fuzz_parser - libFuzzer + ASan target that Mayhem drives
#   parse       - standalone file driver (ASan) used for crash replay
#
# CC defaults to clang because libFuzzer ships with clang. Override on the
# command line if your toolchain differs (e.g. make CC=clang-18).

CC ?= clang
CFLAGS ?= -g -O1 -fno-omit-frame-pointer
SAN_FLAGS ?= -fsanitize=address
FUZZ_FLAGS ?= -fsanitize=address,fuzzer

SRC_DIR := src

.PHONY: all clean

all: fuzz_parser parse

fuzz_parser: $(SRC_DIR)/fuzz_parser.c $(SRC_DIR)/parser.c $(SRC_DIR)/parser.h
	$(CC) $(CFLAGS) $(FUZZ_FLAGS) -I$(SRC_DIR) -o $@ \
		$(SRC_DIR)/fuzz_parser.c $(SRC_DIR)/parser.c

parse: $(SRC_DIR)/main.c $(SRC_DIR)/parser.c $(SRC_DIR)/parser.h
	$(CC) $(CFLAGS) $(SAN_FLAGS) -I$(SRC_DIR) -o $@ \
		$(SRC_DIR)/main.c $(SRC_DIR)/parser.c

clean:
	rm -f fuzz_parser parse
