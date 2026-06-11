CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -O2
TARGET ?= os_course_design
SRC := $(wildcard src/*.c)

ifeq ($(OS),Windows_NT)
TARGET := os_course_design.exe
LDLIBS :=
else
LDLIBS := -pthread
endif

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LDLIBS)

clean:
	rm -f os_course_design os_course_design.exe
