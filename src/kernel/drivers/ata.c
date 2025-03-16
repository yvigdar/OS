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

// Read a word (16-bits) from the data port
static unsigned short read_data(void) {
    unsigned short result;
    result = inb(ATA_PRIMARY_DATA);        // Low byte
    result |= (inb(ATA_PRIMARY_DATA) << 8); // High byte
    return result;
}

// Write a word (16-bits) to the data port
static void write_data(unsigned short value) {
    outb(ATA_PRIMARY_DATA, value & 0xFF);        // Low byte
    outb(ATA_PRIMARY_DATA, (value >> 8) & 0xFF); // High byte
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
    unsigned char* buf = (unsigned char*)buffer;
    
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
        
        // Read 256 words = 512 bytes
        for (int i = 0; i < 256; i++) {
            unsigned short data = read_data();
            buf[i * 2] = data & 0xFF;          // Low byte
            buf[i * 2 + 1] = (data >> 8) & 0xFF; // High byte
        }
        buf += 512; // Move to next sector in buffer
    }
    
    return 0;
}

int ata_write_sectors(unsigned long lba, unsigned char sector_count, const void* buffer) {
    const unsigned char* buf = (const unsigned char*)buffer;
    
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
        
        // Write 256 words = 512 bytes
        for (int i = 0; i < 256; i++) {
            unsigned short data = buf[i * 2] | (buf[i * 2 + 1] << 8);
            write_data(data);
        }
        buf += 512; // Move to next sector in buffer
    }
    
    return 0;
}