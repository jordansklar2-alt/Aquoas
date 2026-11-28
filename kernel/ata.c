#include "aquaos.h"

#define ATA_DATA      0x1F0
#define ATA_SECCOUNT  0x1F2
#define ATA_LBA_LO    0x1F3
#define ATA_LBA_MID   0x1F4
#define ATA_LBA_HI    0x1F5
#define ATA_DRIVE     0x1F6
#define ATA_STATUS    0x1F7
#define ATA_CONTROL   0x3F6

#define ST_BSY  0x80
#define ST_DRQ  0x08
#define ST_ERR  0x01

static int initialized;
static int present;
static uint32_t total_sectors;

int ata_available(void)
{
    return present;
}

uint32_t ata_sectors(void)
{
    return total_sectors;
}

void ata_init(void)
{
    uint16_t id[256];
    uint8_t st;
    int timeout;

    if (initialized)
        return;
    initialized = 1;
    present = 0;

    outb(ATA_CONTROL, 0x02);          /* nIEN: no IDE interrupts */
    outb(ATA_DRIVE, 0xA0);            /* master */
    io_wait();
    io_wait();

    outb(ATA_SECCOUNT, 0);
    outb(ATA_LBA_LO, 0);
    outb(ATA_LBA_MID, 0);
    outb(ATA_LBA_HI, 0);
    outb(ATA_STATUS, 0xEC);           /* IDENTIFY DEVICE */

    st = inb(ATA_STATUS);
    if (st == 0 || st == 0xFF)        /* floating bus / no drive */
        return;

    timeout = 1000000;
    do {
        st = inb(ATA_STATUS);
    } while ((st & ST_BSY) && --timeout);
    if (!timeout || (st & ST_ERR) || !(st & ST_DRQ))
        return;

    insw(ATA_DATA, id, 256);
    total_sectors = (uint32_t)id[60] | ((uint32_t)id[61] << 16);
    present = 1;
}

static int ata_wait_drq(void)
{
    uint8_t st;
    int timeout = 2000000;

    do {
        st = inb(ATA_STATUS);
    } while ((st & ST_BSY) && --timeout);
    if (!timeout || (st & ST_ERR) || !(st & ST_DRQ))
        return -1;
    return 0;
}

int ata_read(uint32_t lba, uint32_t count, void *buf)
{
    uint8_t *dst = buf;

    ata_init();
    if (!present)
        return -1;
    if (total_sectors && lba + count > total_sectors)
        return -1;

    for (uint32_t s = 0; s < count; s++, lba++, dst += 512) {
        outb(ATA_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
        outb(ATA_SECCOUNT, 1);
        outb(ATA_LBA_LO, (uint8_t)lba);
        outb(ATA_LBA_MID, (uint8_t)(lba >> 8));
        outb(ATA_LBA_HI, (uint8_t)(lba >> 16));
        outb(ATA_STATUS, 0x20);       /* READ SECTORS */
        if (ata_wait_drq() != 0)
            return -1;
        insw(ATA_DATA, dst, 256);
        io_wait();
    }
    return 0;
}

int ata_write(uint32_t lba, uint32_t count, const void *buf)
{
    const uint8_t *src = buf;

    ata_init();
    if (!present)
        return -1;
    if (total_sectors && lba + count > total_sectors)
        return -1;

    for (uint32_t s = 0; s < count; s++, lba++, src += 512) {
        outb(ATA_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
        outb(ATA_SECCOUNT, 1);
        outb(ATA_LBA_LO, (uint8_t)lba);
        outb(ATA_LBA_MID, (uint8_t)(lba >> 8));
        outb(ATA_LBA_HI, (uint8_t)(lba >> 16));
        outb(ATA_STATUS, 0x30);       /* WRITE SECTORS */
        if (ata_wait_drq() != 0)
            return -1;
        outsw(ATA_DATA, src, 256);
        io_wait();
    }

    outb(ATA_STATUS, 0xE7);           /* FLUSH CACHE */
    int timeout = 2000000;
    uint8_t st;
    do {
        st = inb(ATA_STATUS);
    } while ((st & ST_BSY) && --timeout);
    if (!timeout || (st & ST_ERR))
        return -1;
    return 0;
}
