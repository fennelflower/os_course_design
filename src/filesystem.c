#include "os_design.h"

#include <stdio.h>
#include <string.h>

#define FS_BLOCK_SIZE 64
#define FS_BLOCK_COUNT 128
#define FS_MAX_FILES 32
#define FS_MAX_BLOCKS_PER_FILE 16
#define FS_NAME_LEN 32

typedef struct {
    char name[FS_NAME_LEN];
    int used;
    int size;
    int block_count;
    int blocks[FS_MAX_BLOCKS_PER_FILE];
} VFile;

static unsigned char fs_disk[FS_BLOCK_COUNT][FS_BLOCK_SIZE];
static int fs_used[FS_BLOCK_COUNT];
static VFile fs_files[FS_MAX_FILES];

static void fs_init(void)
{
    memset(fs_disk, 0, sizeof(fs_disk));
    memset(fs_used, 0, sizeof(fs_used));
    memset(fs_files, 0, sizeof(fs_files));
}

static int fs_find_file(const char *name)
{
    int i;

    for (i = 0; i < FS_MAX_FILES; i++) {
        if (fs_files[i].used && strcmp(fs_files[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

static int fs_find_free_file_slot(void)
{
    int i;

    for (i = 0; i < FS_MAX_FILES; i++) {
        if (!fs_files[i].used) {
            return i;
        }
    }
    return -1;
}

static int fs_free_block_count(void)
{
    int i;
    int count = 0;

    for (i = 0; i < FS_BLOCK_COUNT; i++) {
        if (!fs_used[i]) {
            count++;
        }
    }
    return count;
}

static void fs_release_file_blocks(VFile *file)
{
    int i;

    for (i = 0; i < file->block_count; i++) {
        int block = file->blocks[i];
        if (block >= 0 && block < FS_BLOCK_COUNT) {
            fs_used[block] = 0;
            memset(fs_disk[block], 0, FS_BLOCK_SIZE);
        }
    }
    file->block_count = 0;
    file->size = 0;
}

static int fs_allocate_blocks(int needed, int blocks[])
{
    int i;
    int found = 0;

    if (needed > FS_MAX_BLOCKS_PER_FILE || fs_free_block_count() < needed) {
        return 0;
    }

    for (i = 0; i < FS_BLOCK_COUNT && found < needed; i++) {
        if (!fs_used[i]) {
            blocks[found++] = i;
        }
    }

    for (i = 0; i < found; i++) {
        fs_used[blocks[i]] = 1;
    }
    return 1;
}

static void fs_create(void)
{
    char name[FS_NAME_LEN];
    int slot;

    read_line("File name: ", name, sizeof(name));
    if (name[0] == '\0') {
        printf("File name cannot be empty.\n");
        return;
    }
    if (fs_find_file(name) >= 0) {
        printf("Create failed: file already exists.\n");
        return;
    }

    slot = fs_find_free_file_slot();
    if (slot < 0) {
        printf("Create failed: file table is full.\n");
        return;
    }

    fs_files[slot].used = 1;
    fs_files[slot].size = 0;
    fs_files[slot].block_count = 0;
    (void)snprintf(fs_files[slot].name, sizeof(fs_files[slot].name), "%s", name);
    printf("Created file '%s'.\n", name);
}

static void fs_write(void)
{
    char name[FS_NAME_LEN];
    char data[FS_MAX_BLOCKS_PER_FILE * FS_BLOCK_SIZE];
    int index;
    int needed;
    int new_blocks[FS_MAX_BLOCKS_PER_FILE];
    int i;
    int offset = 0;
    int length;

    read_line("File name: ", name, sizeof(name));
    index = fs_find_file(name);
    if (index < 0) {
        printf("Write failed: file not found.\n");
        return;
    }

    read_line("Content: ", data, sizeof(data));
    length = (int)strlen(data);
    needed = (length + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;

    if (needed == 0) {
        fs_release_file_blocks(&fs_files[index]);
        printf("File '%s' is now empty.\n", name);
        return;
    }
    if (needed > FS_MAX_BLOCKS_PER_FILE) {
        printf("Write failed: file is too large.\n");
        return;
    }

    fs_release_file_blocks(&fs_files[index]);
    if (!fs_allocate_blocks(needed, new_blocks)) {
        printf("Write failed: not enough free blocks.\n");
        return;
    }

    fs_files[index].size = length;
    fs_files[index].block_count = needed;
    for (i = 0; i < needed; i++) {
        int block = new_blocks[i];
        int copy_len = length - offset;

        if (copy_len > FS_BLOCK_SIZE) {
            copy_len = FS_BLOCK_SIZE;
        }

        fs_files[index].blocks[i] = block;
        memset(fs_disk[block], 0, FS_BLOCK_SIZE);
        memcpy(fs_disk[block], data + offset, (size_t)copy_len);
        offset += copy_len;
    }

    printf("Wrote %d bytes to '%s' using %d block(s).\n", length, name, needed);
}

static void fs_read(void)
{
    char name[FS_NAME_LEN];
    char data[FS_MAX_BLOCKS_PER_FILE * FS_BLOCK_SIZE + 1];
    int index;
    int i;
    int offset = 0;
    int remain;

    read_line("File name: ", name, sizeof(name));
    index = fs_find_file(name);
    if (index < 0) {
        printf("Read failed: file not found.\n");
        return;
    }

    remain = fs_files[index].size;
    for (i = 0; i < fs_files[index].block_count; i++) {
        int block = fs_files[index].blocks[i];
        int copy_len = remain > FS_BLOCK_SIZE ? FS_BLOCK_SIZE : remain;

        memcpy(data + offset, fs_disk[block], (size_t)copy_len);
        offset += copy_len;
        remain -= copy_len;
    }
    data[offset] = '\0';

    printf("Content of '%s': %s\n", name, data);
}

static void fs_delete(void)
{
    char name[FS_NAME_LEN];
    int index;

    read_line("File name: ", name, sizeof(name));
    index = fs_find_file(name);
    if (index < 0) {
        printf("Delete failed: file not found.\n");
        return;
    }

    fs_release_file_blocks(&fs_files[index]);
    memset(&fs_files[index], 0, sizeof(fs_files[index]));
    printf("Deleted file '%s'.\n", name);
}

static void fs_list(void)
{
    int i;
    int used_blocks = FS_BLOCK_COUNT - fs_free_block_count();

    printf("\nVirtual file system\n");
    printf("Block size: %d bytes, blocks: %d, used: %d, free: %d\n",
           FS_BLOCK_SIZE, FS_BLOCK_COUNT, used_blocks, FS_BLOCK_COUNT - used_blocks);
    printf("%-20s %-8s %-8s %s\n", "Name", "Size", "Blocks", "Block ids");
    for (i = 0; i < FS_MAX_FILES; i++) {
        int j;

        if (!fs_files[i].used) {
            continue;
        }

        printf("%-20s %-8d %-8d ", fs_files[i].name, fs_files[i].size,
               fs_files[i].block_count);
        for (j = 0; j < fs_files[i].block_count; j++) {
            printf("%d ", fs_files[i].blocks[j]);
        }
        printf("\n");
    }
}

static void fs_demo_write_file(const char *name, const char *content)
{
    int slot = fs_find_free_file_slot();
    int blocks[FS_MAX_BLOCKS_PER_FILE];
    int length = (int)strlen(content);
    int needed = (length + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;
    int offset = 0;
    int i;

    if (slot < 0 || !fs_allocate_blocks(needed, blocks)) {
        return;
    }

    fs_files[slot].used = 1;
    fs_files[slot].size = length;
    fs_files[slot].block_count = needed;
    (void)snprintf(fs_files[slot].name, sizeof(fs_files[slot].name), "%s", name);

    for (i = 0; i < needed; i++) {
        int copy_len = length - offset;
        if (copy_len > FS_BLOCK_SIZE) {
            copy_len = FS_BLOCK_SIZE;
        }
        fs_files[slot].blocks[i] = blocks[i];
        memcpy(fs_disk[blocks[i]], content + offset, (size_t)copy_len);
        offset += copy_len;
    }
}

static void fs_demo(void)
{
    int note_index;

    fs_init();
    printf("\nFile system demo\n");

    fs_demo_write_file("note.txt", "hello virtual file system");
    fs_demo_write_file("log.txt",
                       "block allocation, bitmap management, create, read, write, delete operations");
    fs_list();

    printf("\nDeleting note.txt...\n");
    note_index = fs_find_file("note.txt");
    if (note_index >= 0) {
        fs_release_file_blocks(&fs_files[note_index]);
        memset(&fs_files[note_index], 0, sizeof(VFile));
    }
    fs_list();
}

void run_filesystem_module(void)
{
    fs_init();

    for (;;) {
        int choice;

        printf("\n================ File System ================\n");
        printf("1. Create file\n");
        printf("2. Write file\n");
        printf("3. Read file\n");
        printf("4. Delete file\n");
        printf("5. List files and free blocks\n");
        printf("6. Run demo\n");
        printf("0. Back\n");
        choice = read_int("Select: ", 0, 6);

        switch (choice) {
        case 0:
            return;
        case 1:
            fs_create();
            break;
        case 2:
            fs_write();
            break;
        case 3:
            fs_read();
            break;
        case 4:
            fs_delete();
            break;
        case 5:
            fs_list();
            break;
        case 6:
            fs_demo();
            wait_for_enter();
            break;
        default:
            break;
        }
    }
}
