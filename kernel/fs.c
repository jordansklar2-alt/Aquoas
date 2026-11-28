#include "aquaos.h"

/*
 * AquaFS: a minimal filesystem in a reserved disk zone.
 *
 * LBA 144: superblock + file table (8 entries)
 * LBA 145: data area (127 sectors = ~63 KiB)
 *
 * All files start at data offset 0 and are distinguished by name, which
 * keeps the on-disk format trivially simple for now.
 */

#define FS_ZONE_LBA  144              /* past the kernel (LBA 9 + 128) */
#define FS_MAGIC     0x53465141u      /* "AQFS" */
#define FS_MAX_FILES 8

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t zone_sectors;
    uint32_t file_count;
} fs_super_t;

typedef struct {
    char name[16];
    uint32_t start;
    uint32_t size;
    uint32_t used;
} fs_entry_t;

_Static_assert(sizeof(fs_super_t) == 16, "fs super size");
_Static_assert(sizeof(fs_entry_t) == 28, "fs entry size");

static uint8_t fs_sector[512];
static int mounted;

static fs_super_t *super(void)
{
    return (fs_super_t *)fs_sector;
}

static fs_entry_t *entries(void)
{
    return (fs_entry_t *)(fs_sector + sizeof(fs_super_t));
}

int fs_mount(void)
{
    if (mounted)
        return 0;

    if (ata_read(FS_ZONE_LBA, 1, fs_sector) != 0)
        return -1;

    if (super()->magic != FS_MAGIC) {
        memset(fs_sector, 0, sizeof(fs_sector));
        super()->magic = FS_MAGIC;
        super()->version = 1;
        super()->zone_sectors = 128;
        super()->file_count = 0;
        if (ata_write(FS_ZONE_LBA, 1, fs_sector) != 0)
            return -1;
    }
    mounted = 1;
    return 0;
}

static fs_entry_t *find_entry(const char *name)
{
    fs_entry_t *e = entries();
    for (int i = 0; i < FS_MAX_FILES; i++)
        if (e[i].used && strncmp(e[i].name, name, 16) == 0)
            return &e[i];
    return 0;
}

int fs_read_file(const char *name, void *buf, uint32_t max)
{
    if (fs_mount() != 0)
        return -1;
    fs_entry_t *e = find_entry(name);
    if (!e)
        return -1;
    if (e->size > max)
        return -1;
    uint32_t sectors = (e->size + 511) / 512;
    if (sectors && ata_read(FS_ZONE_LBA + 1 + e->start, sectors, buf) != 0)
        return -1;
    return (int)e->size;
}

int fs_write_file(const char *name, const void *buf, uint32_t len)
{
    if (fs_mount() != 0)
        return -1;

    uint32_t sectors = (len + 511) / 512;
    if (sectors == 0)
        sectors = 1;
    if (sectors > super()->zone_sectors - 1)
        return -1;
    if (ata_write(FS_ZONE_LBA + 1, sectors, buf) != 0)
        return -1;

    fs_entry_t *e = find_entry(name);
    if (!e) {
        if (super()->file_count >= FS_MAX_FILES)
            return -1;
        e = &entries()[super()->file_count++];
        memset(e, 0, sizeof(*e));
        for (int i = 0; i < 15 && name[i]; i++)
            e->name[i] = name[i];
        e->start = 0;
        e->used = 1;
    }
    e->size = len;
    return ata_write(FS_ZONE_LBA, 1, fs_sector);
}
