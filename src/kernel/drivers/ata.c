#include "ata.h"

// Simple I/O delay by reading an unused port
static void io_delay(void) {
    // Reading the alternate status register provides necessary delay
    // and doesn't affect interrupt status
    inb(ATA_PRIMARY_ALT_STATUS);
    inb(ATA_PRIMARY_ALT_STATUS);
    inb(ATA_PRIMARY_ALT_STATUS);
    inb(ATA_PRIMARY_ALT_STATUS);
}

// Read a word (16-bits) from the data port - now using inw directly
static unsigned short read_data(void) {
    return inw(ATA_PRIMARY_DATA);
}

// Write a word (16-bits) to the data port - now using outw directly
static void write_data(unsigned short value) {
    outw(ATA_PRIMARY_DATA, value);
}

static void ata_wait_bsy(void) {
    while (inb(ATA_PRIMARY_STATUS) & ATA_SR_BSY) {
        io_delay();
    }
}

static void ata_wait_drq(void) {
    while (!(inb(ATA_PRIMARY_STATUS) & ATA_SR_DRQ)) {
        io_delay();
    }
}

void ata_init(void) {
    // Select the master drive
    outb(ATA_PRIMARY_DRIVE_HEAD, 0xA0);
    io_delay();

    // Reset the controller
    outb(ATA_PRIMARY_COMMAND, 0x04);
    io_delay();
    outb(ATA_PRIMARY_COMMAND, 0x00);
    io_delay();
}

int ata_identify(void) {
    // Select the master drive
    outb(ATA_PRIMARY_DRIVE_HEAD, 0xA0);
    io_delay();

    // Zero other registers
    outb(ATA_PRIMARY_SECCOUNT, 0);
    outb(ATA_PRIMARY_LBA_LO, 0);
    outb(ATA_PRIMARY_LBA_MID, 0);
    outb(ATA_PRIMARY_LBA_HI, 0);

    // Send IDENTIFY command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_IDENTIFY);
    io_delay();

    // Check if drive exists
    if (inb(ATA_PRIMARY_STATUS) == 0) {
        return -1;  // Drive doesn't exist
    }

    // Wait for data or error
    ata_wait_bsy();
    if (inb(ATA_PRIMARY_STATUS) & ATA_SR_ERR) {
        return -2;  // Error occurred
    }
    // Read identify data
    for (int i = 0; i < 256; i++) {
        read_data();
    }
    return 0;
}

int ata_read_sectors(unsigned long lba, unsigned char sector_count, void* buffer) {
    unsigned short* buf = (unsigned short*)buffer;

    // Wait if busy
    ata_wait_bsy();

    // Select drive and set upper LBA bits
    outb(ATA_PRIMARY_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    io_delay();

    // Send other parameters
    outb(ATA_PRIMARY_SECCOUNT, sector_count);
    outb(ATA_PRIMARY_LBA_LO, lba & 0xFF);
    outb(ATA_PRIMARY_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_PRIMARY_LBA_HI, (lba >> 16) & 0xFF);

    // Send read command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_READ_SECTORS);

    // Read data
    for (int sector = 0; sector < sector_count; sector++) {
        // Wait for data
        ata_wait_bsy();
        ata_wait_drq();

        // Read 256 words (512 bytes) directly into buffer using inw
        for (int i = 0; i < 256; i++) {
            buf[i] = inw(ATA_PRIMARY_DATA);
        }
        buf += 256; // Move to next sector in buffer (256 words = 512 bytes)
    }

    return 0;
}

int ata_write_sectors(unsigned long lba, unsigned char sector_count, const void* buffer) {
    const unsigned short* buf = (const unsigned short*)buffer;

    // Wait if busy
    ata_wait_bsy();

    // Select drive and set upper LBA bits
    outb(ATA_PRIMARY_DRIVE_HEAD, 0xE0 | ((lba >> 24) & 0x0F));
    io_delay();

    // Send other parameters
    outb(ATA_PRIMARY_SECCOUNT, sector_count);
    outb(ATA_PRIMARY_LBA_LO, lba & 0xFF);
    outb(ATA_PRIMARY_LBA_MID, (lba >> 8) & 0xFF);
    outb(ATA_PRIMARY_LBA_HI, (lba >> 16) & 0xFF);

    // Send write command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_WRITE_SECTORS);

    // Write data
    for (int sector = 0; sector < sector_count; sector++) {
        // Wait for drive ready
        ata_wait_bsy();
        ata_wait_drq();

        // Write 256 words (512 bytes) directly from buffer using outw
        for (int i = 0; i < 256; i++) {
            outw(ATA_PRIMARY_DATA, buf[i]);
        }
        buf += 256; // Move to next sector in buffer (256 words = 512 bytes)
    }

    return 0;
}

uint32_t ata_get_sector_count(void) {
    uint16_t identify_data[256];

    // Select the master drive
    outb(ATA_PRIMARY_DRIVE_HEAD, 0xA0);
    io_delay();

    // Zero other registers
    outb(ATA_PRIMARY_SECCOUNT, 0);
    outb(ATA_PRIMARY_LBA_LO, 0);
    outb(ATA_PRIMARY_LBA_MID, 0);
    outb(ATA_PRIMARY_LBA_HI, 0);

    // Send IDENTIFY command
    outb(ATA_PRIMARY_COMMAND, ATA_CMD_IDENTIFY);
    io_delay();

    // Check if drive exists
    if (inb(ATA_PRIMARY_STATUS) == 0) {
        return 0;  // Drive doesn't exist
    }

    // Wait for data or error
    ata_wait_bsy();
    if (inb(ATA_PRIMARY_STATUS) & ATA_SR_ERR) {
        return 0;  // Error occurred
    }

    // Wait for DRQ (data ready)
    ata_wait_drq();

    // Read identify data
    for (int i = 0; i < 256; i++) {
        identify_data[i] = inw(ATA_PRIMARY_DATA);
    }

    // Check if the drive supports LBA48 addressing (words 83 & 86)
    uint16_t command_set = identify_data[83];
    uint16_t enabled_set = identify_data[86];
    uint32_t sector_count = 0;

    if ((command_set & (1 << 10)) && (enabled_set & (1 << 10))) {
        // LBA48 supported and enabled
        // LBA48 total sectors is a 64-bit value in words 100-103
        uint32_t sectors_low = ((uint32_t)identify_data[101] << 16) | identify_data[100];
        uint32_t sectors_high = ((uint32_t)identify_data[103] << 16) | identify_data[102];

        // If 64-bit value fits in 32-bit, use it
        if (sectors_high == 0) {
            sector_count = sectors_low;
        } else {
            // Otherwise use maximum 32-bit value
            sector_count = 0xFFFFFFFF;
        }
    } else {
        // Standard LBA28 addressing
        // LBA28 total sectors is a 28-bit value in words 60-61
        sector_count = ((uint32_t)identify_data[61] << 16) | identify_data[60];
    }

    // Return actual sector count, even if it's 0
    return sector_count;
}
