# The Portal machine as a shared library, for the Python tests (portal.py).
CXX ?= c++
CC ?= cc
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c++23
CFLAGS ?= -O2 -Wall -Wextra -std=c99
EMU = i8085

ifeq ($(shell uname -s),Darwin)
LIB = libportal.dylib
SHARED = -dynamiclib
else
LIB = libportal.so
SHARED = -shared -fPIC
endif

$(LIB): portal.cpp portal.hpp portal_c.cpp portal_c.h $(EMU)/i8085.c $(EMU)/i8085.h
	$(CC) $(CFLAGS) -fPIC -c -o i8085.o $(EMU)/i8085.c
	$(CXX) $(CXXFLAGS) -fPIC -I$(EMU) $(SHARED) -o $@ portal.cpp portal_c.cpp i8085.o
	rm -f i8085.o

test: $(LIB)
	python3 test_portal.py

clean:
	rm -f $(LIB)

.PHONY: test clean
