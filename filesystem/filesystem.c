#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_FILES 32          // 最大 inode 数
#define BLOCK_SIZE 512        // 每个块 512 字节
#define BLOCK_NUM 128         // 总块数
#define MAX_NAME 20           // 文件名长度

/* ---------- 磁盘结构 ---------- */
typedef struct {
    int size;               // 文件大小（字节）
    int blocks[10];         // 直接块索引（最多10个数据块）
    int type;               // 0=空闲，1=普通文件，2=目录
} Inode;

typedef struct {
    char name[MAX_NAME];
    int inode_id;
} DirEntry;

Inode inodes[MAX_FILES];                // inode 表
char blocks[BLOCK_NUM][BLOCK_SIZE];    // 数据块区
int free_blocks[BLOCK_NUM];            // 块位图：1=空闲，0=已占用

int root_inode = 0;                    // 根目录的 inode 编号

/* ---------- 初始化文件系统 ---------- */
void init_fs() {
    // 初始化 inode 表
    for (int i = 0; i < MAX_FILES; i++) {
        inodes[i].type = 0;                     // 空闲
        inodes[i].size = 0;
        for (int j = 0; j < 10; j++)
            inodes[i].blocks[j] = -1;           // 无效块号
    }
    // 初始化块位图：全部空闲
    for (int i = 0; i < BLOCK_NUM; i++)
        free_blocks[i] = 1;

    // 创建根目录
    inodes[root_inode].type = 2;               // 目录类型
    inodes[root_inode].size = 0;
    free_blocks[0] = 0;                        // 占用第0块作为根目录的数据块
    inodes[root_inode].blocks[0] = 0;
    memset(blocks[0], 0, BLOCK_SIZE);          // 清空目录内容
}

/* ---------- 空闲块分配与回收 ---------- */
int alloc_block() {
    for (int i = 0; i < BLOCK_NUM; i++)
        if (free_blocks[i]) {
            free_blocks[i] = 0;                // 标记为已用
            return i;
        }
    return -1;                                 // 无空闲块
}

void free_blocks_of_inode(int ino) {
    for (int i = 0; i < 10; i++) {
        int b = inodes[ino].blocks[i];
        if (b != -1) {
            free_blocks[b] = 1;                // 释放块
            inodes[ino].blocks[i] = -1;
        }
    }
}

int alloc_inode(int type) {
    for (int i = 0; i < MAX_FILES; i++)
        if (inodes[i].type == 0) {             // 找到空闲 inode
            inodes[i].type = type;
            inodes[i].size = 0;
            for (int j = 0; j < 10; j++)
                inodes[i].blocks[j] = -1;
            return i;
        }
    return -1;                                 // 无空闲 inode
}

void free_inode(int ino) {
    free_blocks_of_inode(ino);
    inodes[ino].type = 0;                      // 标记为空闲
}

/* ---------- 目录操作 ---------- */
// 在目录 inode 中查找文件名，返回 inode 编号，未找到返回 -1
int find_in_dir(int dir_ino, const char *name) {
    if (inodes[dir_ino].type != 2) return -1;
    int b = inodes[dir_ino].blocks[0];         // 根目录只用一个块
    DirEntry *entries = (DirEntry*)blocks[b];
    int count = inodes[dir_ino].size / sizeof(DirEntry);
    for (int i = 0; i < count; i++)
        if (strcmp(entries[i].name, name) == 0)
            return entries[i].inode_id;
    return -1;
}

// 向目录添加一个新目录项
void add_dir_entry(int dir_ino, int new_ino, const char *name) {
    int b = inodes[dir_ino].blocks[0];
    DirEntry *entries = (DirEntry*)blocks[b];
    int count = inodes[dir_ino].size / sizeof(DirEntry);
    strcpy(entries[count].name, name);
    entries[count].inode_id = new_ino;
    inodes[dir_ino].size += sizeof(DirEntry);
}

// 从目录中删除指定文件名的目录项
void remove_dir_entry(int dir_ino, const char *name) {
    int b = inodes[dir_ino].blocks[0];
    DirEntry *entries = (DirEntry*)blocks[b];
    int count = inodes[dir_ino].size / sizeof(DirEntry);
    for (int i = 0; i < count; i++) {
        if (strcmp(entries[i].name, name) == 0) {
            // 将最后一个目录项移到当前位置
            if (i != count - 1)
                entries[i] = entries[count - 1];
            inodes[dir_ino].size -= sizeof(DirEntry);
            return;
        }
    }
}

/* ---------- 文件操作 ---------- */
void create_file(const char *name) {
    if (find_in_dir(root_inode, name) != -1) {
        printf("文件或目录已存在\n");
        return;
    }
    int ino = alloc_inode(1);                  // 普通文件
    if (ino == -1) {
        printf("inode 不足\n");
        return;
    }
    // 预分配一个数据块（即使为空文件也分配，简化实现）
    int b = alloc_block();
    if (b == -1) {
        free_inode(ino);
        printf("磁盘空间不足\n");
        return;
    }
    inodes[ino].blocks[0] = b;
    add_dir_entry(root_inode, ino, name);
    printf("文件 %s 创建成功 (inode %d, 数据块 %d)\n", name, ino, b);
}

void write_file(const char *name, const char *data) {
    int ino = find_in_dir(root_inode, name);
    if (ino == -1 || inodes[ino].type != 1) {
        printf("文件不存在\n");
        return;
    }
    // 释放原有数据块
    free_blocks_of_inode(ino);
    int len = strlen(data);
    int blocks_needed = (len + BLOCK_SIZE - 1) / BLOCK_SIZE;
    if (blocks_needed > 10) {
        printf("文件过大（最大支持 %d 字节）\n", 10 * BLOCK_SIZE);
        return;
    }
    for (int i = 0; i < blocks_needed; i++) {
        int b = alloc_block();
        if (b == -1) {
            printf("磁盘空间不足，写入失败\n");
            return;
        }
        inodes[ino].blocks[i] = b;
        int copy_len = (i == blocks_needed - 1) ? (len - i * BLOCK_SIZE) : BLOCK_SIZE;
        memcpy(blocks[b], data + i * BLOCK_SIZE, copy_len);
    }
    inodes[ino].size = len;
    printf("写入成功 (%d 字节)\n", len);
}

void read_file(const char *name) {
    int ino = find_in_dir(root_inode, name);
    if (ino == -1 || inodes[ino].type != 1) {
        printf("文件不存在\n");
        return;
    }
    printf("内容: ");
    for (int i = 0; i < 10 && inodes[ino].blocks[i] != -1; i++) {
        int b = inodes[ino].blocks[i];
        fwrite(blocks[b], 1, BLOCK_SIZE, stdout);   // 输出块内容
    }
    printf("\n");
}

void delete_file(const char *name) {
    int ino = find_in_dir(root_inode, name);
    if (ino == -1) {
        printf("文件不存在\n");
        return;
    }
    if (inodes[ino].type == 2) {
        printf("不能直接删除目录\n");
        return;
    }
    remove_dir_entry(root_inode, name);
    free_inode(ino);
    printf("文件 %s 已删除\n", name);
}

/* ---------- 系统状态展示 ---------- */
void list_dir() {
    int b = inodes[root_inode].blocks[0];
    DirEntry *entries = (DirEntry*)blocks[b];
    int count = inodes[root_inode].size / sizeof(DirEntry);
    printf("\n目录内容:\n");
    printf("%-15s %-6s %-8s %-6s\n", "文件名", "类型", "大小(字节)", "inode");
    for (int i = 0; i < count; i++) {
        int ino = entries[i].inode_id;
        printf("%-15s %-6s %-8d %-6d\n",
               entries[i].name,
               inodes[ino].type == 1 ? "文件" : "目录",
               inodes[ino].size,
               ino);
    }
}

void show_bitmap() {
    printf("\n数据块位图（1=空闲,0=占用）:\n");
    // 仅显示前 20 块作为示例，实际可显示全部
    for (int i = 0; i < 20 && i < BLOCK_NUM; i++) {
        printf("%d ", free_blocks[i]);
        if ((i + 1) % 10 == 0) printf("\n");
    }
    printf("...\n");
}

/* ---------- 交互式命令 ---------- */
int main() {
    init_fs();
    char cmd[20], name[MAX_NAME], data[BLOCK_SIZE * 10];  // 支持大文件输入
    printf("========== 简易文件系统 ==========\n");
    printf("命令: touch, write, read, rm, ls, bitmap, exit\n");
    printf("注意: write 命令后跟文件名，然后在新一行输入文件内容（以换行结束）\n");
    while (1) {
        printf(">> ");
        scanf("%s", cmd);
        if (strcmp(cmd, "touch") == 0) {
            scanf("%s", name);
            create_file(name);
        } else if (strcmp(cmd, "write") == 0) {
            scanf("%s", name);
            getchar();  // 吸收空格
            fgets(data, sizeof(data), stdin);
            data[strcspn(data, "\n")] = 0;  // 移除末尾换行
            write_file(name, data);
        } else if (strcmp(cmd, "read") == 0) {
            scanf("%s", name);
            read_file(name);
        } else if (strcmp(cmd, "rm") == 0) {
            scanf("%s", name);
            delete_file(name);
        } else if (strcmp(cmd, "ls") == 0) {
            list_dir();
        } else if (strcmp(cmd, "bitmap") == 0) {
            show_bitmap();
        } else if (strcmp(cmd, "exit") == 0) {
            break;
        } else {
            printf("未知命令\n");
        }
    }
    return 0;
}
