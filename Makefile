CC = gcc
CFLAGS = -Wall -Wextra -g
LDFLAGS = -lpthread

# 所有目标
all: scheduler memory sync filesystem

scheduler: scheduler/scheduler.c
	$(CC) $(CFLAGS) $< -o $@

memory: memory/memory.c
	$(CC) $(CFLAGS) $< -o $@

sync: sync/sync.c
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

filesystem: filesystem/filesystem.c
	$(CC) $(CFLAGS) $< -o $@

# 清理可执行文件
clean:
	rm -f scheduler memory sync filesystem

.PHONY: all clean
