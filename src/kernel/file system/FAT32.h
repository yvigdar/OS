#ifndef FAT32_H
#define FAT32_H

#include "helper.h"
#include "../drivers/ata.h"  // Include the ATA driver header
#include "../paging/heap.h"

#define SECTOR_SIZE 512
#define CLUSTER_SIZE 4096  // 8 sectors per cluster
#define MAX_FILENAME 256
#define MAX_PATH 260
#define SECTORS_PER_CLUSTER 8
#define ROOT_DIR_CLUSTER 2

// FAT32 specific constants
#define FAT_ENTRY_SIZE 4
#define EOC_MARKER 0x0FFFFFF8  // End of cluster chain marker
#define BAD_CLUSTER 0x0FFFFFF7
#define FREE_CLUSTER 0x00000000

// LFN constants
#define LFN_ENTRY_SIZE 32
#define MAX_LFN_ENTRIES 20

// Simulated disk size: 32MB (for initialization or error checking)
#define DISK_SIZE (32 * 1024 * 1024)
#define TOTAL_SECTORS (DISK_SIZE / SECTOR_SIZE)
#define RESERVED_SECTORS 32
#define FAT_SIZE_SECTORS 512  // Arbitrary for this simulation
#define TOTAL_CLUSTERS ((DISK_SIZE - (RESERVED_SECTORS + FAT_SIZE_SECTORS) * SECTOR_SIZE) / CLUSTER_SIZE)

// FAT32 structures
#pragma pack(push, 1)

// Boot Sector structure
typedef struct {
    uint8_t jump_boot[3];
    uint8_t oem_name[8];
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t num_fats;
    uint16_t root_entries;
    uint16_t total_sectors_16;
    uint8_t media_type;
    uint16_t fat_size_16;
    uint16_t sectors_per_track;
    uint16_t number_of_heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;
    uint32_t fat_size_32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info;
    uint16_t backup_boot_sector;
    uint8_t reserved[12];
    uint8_t drive_number;
    uint8_t reserved1;
    uint8_t boot_signature;
    uint32_t volume_id;
    uint8_t volume_label[11];
    uint8_t fs_type[8];
} BootSector;

// Standard 8.3 Directory Entry
typedef struct {
    uint8_t name[8];
    uint8_t ext[3];
    uint8_t attributes;
    uint8_t reserved;
    uint8_t create_time_tenth;
    uint16_t create_time;
    uint16_t create_date;
    uint16_t last_access_date;
    uint16_t first_cluster_high;
    uint16_t write_time;
    uint16_t write_date;
    uint16_t first_cluster_low;
    uint32_t file_size;
} DirEntry;

// LFN Entry
typedef struct {
    uint8_t sequence_number;
    uint16_t name1[5];
    uint8_t attributes;
    uint8_t type;
    uint8_t checksum;
    uint16_t name2[6];
    uint16_t first_cluster;
    uint16_t name3[2];
} LFNEntry;

#pragma pack(pop)

// File system state
typedef struct {
    BootSector boot_sector_cache;  // Cache of boot sector
    uint32_t* fat_cache;           // Cache of FAT entries
    uint32_t total_clusters;
    uint32_t data_start_sector;
    BOOL use_physical_disk;        // Flag to determine if using physical disk or simulation
    uint8_t* disk;                 // Only used for simulation mode
} FileSystem;

// Function declarations
FileSystem* initialize_filesystem(BOOL use_physical_disk);
void cleanup_filesystem(FileSystem* fs);
uint32_t allocate_cluster(FileSystem* fs);
void free_cluster(FileSystem* fs, uint32_t cluster);
uint32_t get_next_cluster(FileSystem* fs, uint32_t current_cluster);
void set_next_cluster(FileSystem* fs, uint32_t current_cluster, uint32_t next_cluster);
BOOL create_file(FileSystem* fs, const char* path, const char* name);
BOOL create_directory(FileSystem* fs, const char* path, const char* name);
BOOL delete_file(FileSystem* fs, const char* path);
BOOL read_file(FileSystem* fs, const char* path, void* buffer, size_t* size);
BOOL write_file(FileSystem* fs, const char* path, const void* buffer, size_t size);
BOOL rename_file(FileSystem* fs, const char* old_path, const char* new_name);
BOOL modify_file(FileSystem* fs, const char* path, const void* buffer, size_t offset, size_t size);
BOOL append_to_file(FileSystem* fs, const char* path, const void* buffer, size_t size);
BOOL is_name_unique(FileSystem* fs, uint32_t dir_cluster, const char* name);
uint8_t calculate_lfn_checksum(const uint8_t* shortname);
void generate_short_name(const char* longname, uint8_t* shortname);
uint32_t cluster_to_sector(FileSystem* fs, uint32_t cluster);
void read_sector(FileSystem* fs, uint32_t sector, void* buffer);
void write_sector(FileSystem* fs, uint32_t sector, const void* buffer);
BOOL find_directory_entry(FileSystem* fs, const char* path, DirEntry* entry, uint32_t* parent_cluster, uint32_t* entry_offset);
BOOL parse_path(const char* path, char* directory, char* filename);
void create_lfn_entries(FileSystem* fs, uint32_t cluster, uint32_t* offset, const char* name, uint8_t* shortname);
BOOL find_free_directory_space(FileSystem* fs, uint32_t cluster, uint32_t needed_entries, uint32_t* offset);
int format_shortname(const uint8_t* shortname, char* output);

#endif