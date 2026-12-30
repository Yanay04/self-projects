/*****************************
 * Written by: Yanay Shem Tov
 *
 * Description:
 *****************************/

#include <ext2fs/ext2_fs.h> /* ext2 super block */
#include <fcntl.h> /* open */
#include <unistd.h> /* close, lseek */
#include <stdio.h> /* printf, perror */
#include <stdlib.h> /* malloc */
#include <string.h> /* memcmp */
#include <sys/stat.h> /* S_ISDIR, S_ISREG */

#define BASE_OFFSET (0x400)    /* locates beginning of the super block (first group) */
#define BLOCK_DEVICE_PATH "/dev/ram0"
#define BLOCK_OFFSET(block) ((block)*(block_size))

#define NOT_FOUND (2)
#define FILE_NAME "hello.txt"

#define SUCCESS (0)
#define FAIL (1)

static unsigned int block_size = 0;

/* =========== Helpers ========== */

/* reads one block (block_size bytes) from the device into buffer */
static int ReadBlock(int fd, unsigned int block_no, void* buffer);

/* reads inode number inode_no (1-based) of the given group into inode */
static int ReadInode(int fd, unsigned int inode_no, const struct ext2_super_block* super, const struct ext2_group_desc* group, struct ext2_inode* inode);

/* prints every valid entry of a directory (first data block only) */
static int PrintDir(int fd, const struct ext2_inode* dir_inode);

/* looks name up in a directory; SUCCESS and *inode_no if found, NOT_FOUND if not, FAIL on error */
static int FindInDir(int fd, const struct ext2_inode* dir_inode, const char* name, unsigned int* inode_no);

/* prints the content of a regular file (direct blocks only), up to i_size bytes */
static int PrintFile(int fd, const struct ext2_inode* file_inode);

/* =========== Stages: each one reads, validates and prints its part ========== */

/* reads the super block, validates the magic, sets block_size and prints it */
static int HandleSuperBlock(int fd, struct ext2_super_block* super);

/* reads the group descriptor that follows the super block and prints it */
static int HandleGroup(int fd, const struct ext2_super_block* super, struct ext2_group_desc* group);

/* reads the root inode (#2) and prints its attributes and block pointers */
static int HandleRootInode(int fd, const struct ext2_super_block* super, const struct ext2_group_desc* group, struct ext2_inode* root);

/* checks that the inode is a directory and lists its entries */
static int HandleList(int fd, const struct ext2_inode* dir_inode);

/* finds name in the root directory, reads its inode and prints the file content */
static int HandleFile(int fd, const struct ext2_super_block* super, const struct ext2_group_desc* group, const struct ext2_inode* root, const char* name);

int main(void)
{
    struct ext2_super_block super = {0};
    struct ext2_group_desc group = {0};
    struct ext2_inode root = {0};
    int status = FAIL;
    int fd = open(BLOCK_DEVICE_PATH, O_RDONLY);

    if (-1 == fd)
    {
        perror("open");
        return (FAIL);
    }

    if (SUCCESS == HandleSuperBlock(fd, &super) &&
        SUCCESS == HandleGroup(fd, &super, &group) &&
        SUCCESS == HandleRootInode(fd, &super, &group, &root) &&
        SUCCESS == HandleList(fd, &root) &&
        SUCCESS == HandleFile(fd, &super, &group, &root, FILE_NAME))
    {
        status = SUCCESS;
    }

    close(fd);

    return (status);
}

/* =========== Stages ========== */

static int HandleSuperBlock(int fd, struct ext2_super_block* super)
{
    ssize_t bytes_read = 0;
    unsigned int group_count = 0;

    if (-1 == lseek(fd, BASE_OFFSET, SEEK_SET))
    {
        perror("lseek");
        return (FAIL);
    }

    bytes_read = read(fd, super, sizeof(*super));
    if (sizeof(*super) != (size_t)bytes_read)
    {
        perror("read super");
        return (FAIL);
    }

    if (EXT2_SUPER_MAGIC != super->s_magic)
    {
        fprintf(stderr, "the filesystem is not ext2\n");
        return (FAIL);
    }

    block_size = 1024 << super->s_log_block_size;
    group_count = 1 + (super->s_blocks_count - 1) / super->s_blocks_per_group;

    printf("======== Reading super-block from device ============ " BLOCK_DEVICE_PATH ":\n");
    printf("Inodes count: %u\n", super->s_inodes_count);
    printf("Blocks count: %u\n", super->s_blocks_count);
    printf("Free blocks count: %u\n", super->s_free_blocks_count);
    printf("Free inodes count: %u\n", super->s_free_inodes_count);
    printf("First data block: %u\n", super->s_first_data_block);
    printf("Block size: %u\n", block_size);
    printf("Blocks per group: %u\n", super->s_blocks_per_group);
    printf("Inodes per group: %u\n", super->s_inodes_per_group);
    printf("Revision level: %u\n", super->s_rev_level);
    printf("First non-reserved inode: %u\n", super->s_first_ino);
    printf("Size of inode structure: %hu\n", super->s_inode_size);
    printf("Magic: %#x\n", super->s_magic);
    printf("Group count: %u\n", group_count);

    printf("\n");

    return (SUCCESS);
}

static int HandleGroup(int fd, const struct ext2_super_block* super,
                       struct ext2_group_desc* group)
{
    ssize_t bytes_read = 0;
    unsigned int group_offset = (super->s_first_data_block + 1) * block_size;

    if (-1 == lseek(fd, group_offset, SEEK_SET))
    {
        perror("lseek");
        return (FAIL);
    }

    bytes_read = read(fd, group, sizeof(*group));
    if (sizeof(*group) != (size_t)bytes_read)
    {
        perror("read group");
        return (FAIL);
    }

    printf("============= Reading group descriptor from device =============" BLOCK_DEVICE_PATH ":\n");
    printf("Block bitmap: %u\n", group->bg_block_bitmap);
    printf("Inode bitmap: %u\n", group->bg_inode_bitmap);
    printf("Inode table: %u\n", group->bg_inode_table);
    printf("Free blocks count: %hu\n", group->bg_free_blocks_count);
    printf("Free inodes count: %hu\n", group->bg_free_inodes_count);
    printf("Used dirs count: %hu\n", group->bg_used_dirs_count);

    printf("\n");

    return (SUCCESS);
}

static int HandleRootInode(int fd, const struct ext2_super_block* super,
                           const struct ext2_group_desc* group, struct ext2_inode* root)
{
    unsigned int i = 0;

    if (SUCCESS != ReadInode(fd, EXT2_ROOT_INO, super, group, root))
    {
        fprintf(stderr, "failed to read root inode\n");
        return (FAIL);
    }

    printf("======= Reading root inode ======== \n");
    printf("File mode: %#o\n", root->i_mode);
    printf("Owner UID: %hu\n", root->i_uid);
    printf("Size: %u bytes\n", root->i_size);
    printf("Blocks: %u\n", root->i_blocks);

    printf("\n");

    for (i = 0; i < EXT2_N_BLOCKS; ++i)
    {
        if (i < EXT2_NDIR_BLOCKS)
        {
            printf("Block %2u : %u\n", i, root->i_block[i]);
        }
        else if (EXT2_IND_BLOCK == i)
        {    /* single indirect block */
            printf("Single: %u\n", root->i_block[i]);
        }
        else if (EXT2_DIND_BLOCK == i)    /* double indirect block */
        {
            printf("Double: %u\n", root->i_block[i]);
        }
        else if (EXT2_TIND_BLOCK == i)    /* triple indirect block */
        {
            printf("Triple: %u\n", root->i_block[i]);
        }
    }

    printf("\n");

    return (SUCCESS);
}

static int HandleList(int fd, const struct ext2_inode* dir_inode)
{
    if (0 == S_ISDIR(dir_inode->i_mode))
    {
        fprintf(stderr, "root inode is not a directory\n");
        return (FAIL);
    }

    printf("=========== Reading root directory: =============\n");
    if (SUCCESS != PrintDir(fd, dir_inode))
    {
        fprintf(stderr, "failed to read root directory\n");
        return (FAIL);
    }

    return (SUCCESS);
}

static int HandleFile(int fd, const struct ext2_super_block* super,
                      const struct ext2_group_desc* group, const struct ext2_inode* root,
                      const char* name)
{
    struct ext2_inode file_inode = {0};
    unsigned int file_inode_no = 0;
    int status = FindInDir(fd, root, name, &file_inode_no);

    if (NOT_FOUND == status)
    {
        fprintf(stderr, "%s: no such file\n", name);
        return (FAIL);
    }
    if (SUCCESS != status)
    {
        fprintf(stderr, "failed to search root directory\n");
        return (FAIL);
    }

    if (SUCCESS != ReadInode(fd, file_inode_no, super, group, &file_inode))
    {
        fprintf(stderr, "failed to read inode %u\n", file_inode_no);
        return (FAIL);
    }

    if (0 == S_ISREG(file_inode.i_mode))
    {
        fprintf(stderr, "%s: not a regular file\n", name);
        return (FAIL);
    }

    printf("========= Reading file %s (inode %u, %u bytes): ==========\n",
           name, file_inode_no, file_inode.i_size);
    if (SUCCESS != PrintFile(fd, &file_inode))
    {
        fprintf(stderr, "failed to read file content\n");
        return (FAIL);
    }

    return (SUCCESS);
}

/* =========== Helpers ========== */

static int ReadBlock(int fd, unsigned int block_no, void* buffer)
{
    long offset = BLOCK_OFFSET(block_no);

    if (-1 == lseek(fd, offset, SEEK_SET))
    {
        return (FAIL);
    }
    if (block_size != (size_t)read(fd, buffer, block_size))
    {
        return (FAIL);
    }

    return (SUCCESS);
}

static int ReadInode(int fd, unsigned int inode_no, const struct ext2_super_block* super,
                     const struct ext2_group_desc* group, struct ext2_inode* inode)
{
    long offset = BLOCK_OFFSET(group->bg_inode_table) +
                    (long)(inode_no - 1) * super->s_inode_size;
    if (-1 == lseek(fd, offset, SEEK_SET))
    {
        return (FAIL);
    }

    if (sizeof(struct ext2_inode) != (size_t)read(fd, inode, sizeof(struct ext2_inode)))
    {
        return (FAIL);
    }

    return (SUCCESS);
}

static int PrintDir(int fd, const struct ext2_inode* dir_inode)
{
    char* buffer = NULL;
    unsigned int offset = 0;
    struct ext2_dir_entry_2* entry = NULL;

    buffer = malloc(block_size);
    if (NULL == buffer)
    {
        return (FAIL);
    }

    if (SUCCESS != ReadBlock(fd, dir_inode->i_block[0], buffer))
    {
        free(buffer);
        buffer = NULL;

        return (FAIL);
    }

    while (block_size > offset)
    {
        entry = (struct ext2_dir_entry_2 *) (buffer + offset);

        if (0 == entry->rec_len)
        {
            break;
        }

        if (0 != entry->inode)
        {
            printf("%10u %5hu %2u %u %.*s\n", entry->inode, entry->rec_len,
                   entry->name_len, entry->file_type,
                   entry->name_len, entry->name);
        }

        offset += entry->rec_len;
    }

    free(buffer);
    buffer = NULL;

    return (SUCCESS);
}

static int FindInDir(int fd, const struct ext2_inode* dir_inode, const char* name,
                     unsigned int* inode_no)
{
    char* buffer = NULL;
    unsigned int offset = 0;
    size_t name_len = strlen(name);
    struct ext2_dir_entry_2* entry = NULL;
    int status = NOT_FOUND;

    buffer = malloc(block_size);
    if (NULL == buffer)
    {
        return (FAIL);
    }

    if (SUCCESS != ReadBlock(fd, dir_inode->i_block[0], buffer))
    {
        free(buffer);
        buffer = NULL;

        return (FAIL);
    }

    while (block_size > offset)
    {
        entry = (struct ext2_dir_entry_2 *) (buffer + offset);

        if (0 == entry->rec_len)
        {
            break;
        }

        if (0 != entry->inode && name_len == entry->name_len &&
            0 == memcmp(entry->name, name, name_len))
        {
            *inode_no = entry->inode;
            status = SUCCESS;
            break;
        }

        offset += entry->rec_len;
    }

    free(buffer);
    buffer = NULL;

    return (status);
}

static int PrintFile(int fd, const struct ext2_inode* file_inode)
{
    char* buffer = NULL;
    unsigned int remaining = file_inode->i_size;
    unsigned int to_print = 0;
    unsigned int i = 0;

    buffer = malloc(block_size);
    if (NULL == buffer)
    {
        return (FAIL);
    }

    for (i = 0; i < EXT2_NDIR_BLOCKS && 0 < remaining && 0 != file_inode->i_block[i]; ++i)
    {
        if (SUCCESS != ReadBlock(fd, file_inode->i_block[i], buffer))
        {
            free(buffer);
            buffer = NULL;

            return (FAIL);
        }

        to_print = (remaining < block_size) ? remaining : block_size;
        fwrite(buffer, 1, to_print, stdout);
        remaining -= to_print;
    }

    free(buffer);
    buffer = NULL;

    return (SUCCESS);
}
