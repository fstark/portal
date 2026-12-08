CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -std=c99

ifeq ($(shell uname -s),Darwin)
LIB = libi8085.dylib
SHARED = -dynamiclib
else
LIB = libi8085.so
SHARED = -shared -fPIC
endif

$(LIB): i8085.c i8085.h
	$(CC) $(CFLAGS) $(SHARED) -o $@ i8085.c

test: $(LIB)
	python3 test_i8085.py
	python3 test_asm.py

clean:
	rm -f $(LIB)

.PHONY: test clean
