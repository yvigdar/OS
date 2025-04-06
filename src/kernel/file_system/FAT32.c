#include "FAT32.h"

// Cache size for FAT (to avoid excessive reads/writes to disk)
#define FAT_CACHE_SIZE (FAT_SIZE_SECTORS * SECTOR_SIZE / sizeof(uint32_t))

// Buffer for sector operations
static uint8_t sector_buffer[SECTOR_SIZE];
static uint32_t static_fat_cache[FAT_CACHE_SIZE];
static FileSystem static_filesystem;

BOOL format_physical_disk_fat32(uint32_t total_sectors)
{
    // Buffer for writing sectors
    uint8_t buffer[SECTOR_SIZE];

    // Validate parameters
    if (total_sectors < (RESERVED_SECTORS + 2 * FAT_SIZE_SECTORS + SECTORS_PER_CLUSTER)) {
        // Disk too small
        return FALSE;
    }

    // Calculate basic parameters
    uint32_t total_clusters = (total_sectors - RESERVED_SECTORS - 2 * FAT_SIZE_SECTORS) / SECTORS_PER_CLUSTER;

    // Clear the buffer to zeros
    memset(buffer, 0, SECTOR_SIZE);

    // 1. Initialize Boot Sector
    BootSector* boot_sector = (BootSector*)buffer;
    // Common boot sector fields
    boot_sector->jump_boot[0] = 0xEB;          // JMP instruction
    boot_sector->jump_boot[1] = 0x58;          // JMP offset
    boot_sector->jump_boot[2] = 0x90;          // NOP

    memcpy(boot_sector->oem_name, "MYFAT32 ", 8);   // OEM Name

    // BIOS Parameter Block
    boot_sector->bytes_per_sector = SECTOR_SIZE;
    boot_sector->sectors_per_cluster = SECTORS_PER_CLUSTER;
    boot_sector->reserved_sectors = RESERVED_SECTORS;
    boot_sector->num_fats = 2;                      // Standard value is 2 FAT copies
    boot_sector->root_entries = 0;                  // Not used in FAT32
    boot_sector->total_sectors_16 = 0;              // Use 32-bit field instead
    boot_sector->media_types = 0xF8;                // Fixed disk
    boot_sector->fat_size_16 = 0;                   // Use FAT32 field instead
    boot_sector->sectors_per_track = 63;            // Default value
    boot_sector->number_of_heads = 255;             // Default value
    boot_sector->hidden_sectors = 0;
    boot_sector->total_sectors_32 = total_sectors;
    // FAT32 specific fields
    boot_sector->fat_size_32 = FAT_SIZE_SECTORS;
    boot_sector->ext_flags = 0;
    boot_sector->fs_version = 0;
    boot_sector->root_cluster = ROOT_DIR_CLUSTER;   // First cluster of root directory
    boot_sector->fs_info = 1;                       // FSInfo structure sector
    boot_sector->backup_boot_sector = 6;            // Backup boot sector
    memset(boot_sector->reserved, 0, 12);           // Reserved field

    boot_sector->drive_number = 0x80;               // Hard disk
    boot_sector->reserved1 = 0;
    boot_sector->boot_signature = 0x29;             // Extended boot signature

    // Generate volume ID (serial number) using current time
    uint32_t t = 0;
    boot_sector->volume_id = t;

    memcpy(boot_sector->volume_label, "NO NAME    ", 11);  // Volume label
    memcpy(boot_sector->fs_types, "FAT32   ", 8);          // Filesystem type

    // Boot signature
    buffer[510] = 0x55;
    buffer[511] = 0xAA;

    // Write boot sector
    if (ata_write_sectors(0, 1, buffer) != 0) {
        return FALSE;
    }
    // 2. Write FSInfo Sector
    memset(buffer, 0, SECTOR_SIZE);

    // FSInfo structure
    uint32_t* fsinfo = (uint32_t*)buffer;
    fsinfo[0] = 0x41615252;                 // LeadSignature
    fsinfo[120] = 0x61417272;               // StrucSignature
    fsinfo[121] = total_clusters - 1;       // Free clusters count
    fsinfo[122] = 3;                        // Next free cluster
    fsinfo[123] = 0xAA550000;               // TrailSignature

    // Write FSInfo sector
    if (ata_write_sectors(1, 1, buffer) != 0) {
        return FALSE;
    }

    // 3. Initialize both FATs
    memset(buffer, 0, SECTOR_SIZE);

    // First sector of each FAT has special entries
    uint32_t* fat_entries = (uint32_t*)buffer;
    fat_entries[0] = 0x0FFFFFF8;            // Media descriptor
    fat_entries[1] = 0x0FFFFFFF;            // End marker
    fat_entries[2] = 0x0FFFFFFF;            // Root directory EOC

    // Write first sector of each FAT
    if (ata_write_sectors(RESERVED_SECTORS, 1, buffer) != 0 || ata_write_sectors(RESERVED_SECTORS + FAT_SIZE_SECTORS, 1, buffer) != 0) {
        return FALSE;
    }

    // Zero out the rest of both FATs
    memset(buffer, 0, SECTOR_SIZE);
    for (uint32_t i = 1; i < FAT_SIZE_SECTORS; i++) {
        if (ata_write_sectors(RESERVED_SECTORS + i, 1, buffer) != 0 || ata_write_sectors(RESERVED_SECTORS + FAT_SIZE_SECTORS + i, 1, buffer) != 0) {
            return FALSE;
        }
    }

    // 4. Initialize root directory
    memset(buffer, 0, SECTOR_SIZE);

    // Calculate first sector of root directory
    uint32_t root_dir_sector = RESERVED_SECTORS + (2 * FAT_SIZE_SECTORS) +
    (ROOT_DIR_CLUSTER - 2) * SECTORS_PER_CLUSTER;

    // Write empty root directory
    if (ata_write_sectors(root_dir_sector, 1, buffer) != 0) {
        return FALSE;
    }
    // Format successful
    return TRUE;
}

int format_shortname(const uint8_t* shortname, char* output)
{
    int i, pos = 0;

    // Process name part (first 8 bytes)
    for (i = 0; i < 8; i++) {
        // Skip trailing spaces in name part
        if (shortname[i] == ' ') {
            // Check if it's a trailing space (all remaining chars are spaces)
            int all_spaces = 1;
            for (int j = i; j < 8; j++) {
                if (shortname[j] != ' ') {
                    all_spaces = 0;
                    break;
                }
            }
            if (all_spaces) break;
        }
        output[pos++] = shortname[i];
    }

    // Check if extension exists (not all spaces)
    int has_extension = 0;
    for (i = 8; i < 11; i++) {
        if (shortname[i] != ' ') {
            has_extension = 1;
            break;
        }
    }

    // Add dot and extension if extension exists
    if (has_extension) {
        output[pos++] = '.';
        for (i = 8; i < 11; i++) {
            if (shortname[i] != ' ') {
                output[pos++] = shortname[i];
            }
        }
    }

    // Add null terminator
    output[pos] = '\0';

    return pos;
}

FileSystem* initialize_filesystem()
{
    FileSystem* fs = &static_filesystem;

    // Initialize file system state
    fs->fat_cache = static_fat_cache;
    // Check if disk is accessible
    if (ata_identify() != 0) {
        return NULL;
    }

    // Get total number of sectors from the ATA driver
    uint32_t total_sectors = ata_get_sector_count();
    if (total_sectors == 0) {
        return NULL;
    }
    // Try to read boot sector
    if (ata_read_sectors(0, 1, &fs->boot_sector_cache) != 0) {
        // Boot sector read failed, try to format the disk
        if (!format_physical_disk_fat32(total_sectors)) {
            return NULL; // Format failed
        }
        // Read the newly formatted boot sector
        if (ata_read_sectors(0, 1, &fs->boot_sector_cache) != 0) {
            return NULL;
        }
    }
    // Validate boot sector (basic sanity check)
    if (fs->boot_sector_cache.bytes_per_sector != SECTOR_SIZE || fs->boot_sector_cache.sectors_per_cluster != SECTORS_PER_CLUSTER) {
        // Invalid boot sector, try to format
        if (!format_physical_disk_fat32(total_sectors)) {
            return NULL; // Format failed
        }

        // Read the newly formatted boot sector
        if (ata_read_sectors(0, 1, &fs->boot_sector_cache) != 0) {
            return NULL;
        }
    }
    // Read FAT into cache
    for (uint32_t i = 0; i < FAT_SIZE_SECTORS; i++) {
        if (ata_read_sectors(RESERVED_SECTORS + i, 1, sector_buffer) != 0) {
            return NULL;
        }
        // Copy sector data to FAT cache - properly index into the cache
        uint32_t* cache_ptr = fs->fat_cache + (i * SECTOR_SIZE / sizeof(uint32_t));
        memcpy(cache_ptr, sector_buffer, SECTOR_SIZE);
    }
    // Initialize filesystem parameters
    fs->total_clusters = (total_sectors - RESERVED_SECTORS - 2 * FAT_SIZE_SECTORS) / SECTORS_PER_CLUSTER;
    fs->data_start_sector = RESERVED_SECTORS + (fs->boot_sector_cache.num_fats * FAT_SIZE_SECTORS);

    return fs;
}


void cleanup_filesystem(FileSystem* fs)
{
    if (fs) {
        // Flush FAT cache to disk
        for (uint32_t i = 0; i < FAT_SIZE_SECTORS; i++) {
            memcpy(sector_buffer,
                   fs->fat_cache + (i * SECTOR_SIZE / sizeof(uint32_t)),
                   SECTOR_SIZE);
            ata_write_sectors(RESERVED_SECTORS + i, 1, sector_buffer);
        }
    }
}

uint32_t allocate_cluster(FileSystem* fs)
{
    for (uint32_t i = 2; i < fs->total_clusters; i++) {
        if (fs->fat_cache[i] == FREE_CLUSTER) {
            fs->fat_cache[i] = EOC_MARKER;
            return i;
        }
    }
    return 0;
}

void free_cluster(FileSystem* fs, uint32_t cluster)
{
    if (cluster >= 2 && cluster < fs->total_clusters) {
        fs->fat_cache[cluster] = FREE_CLUSTER;
    }
}

uint32_t get_next_cluster(FileSystem* fs, uint32_t current_cluster)
{
    if (current_cluster < 2 || current_cluster >= fs->total_clusters) {
        return EOC_MARKER;
    }
    return fs->fat_cache[current_cluster];
}

void set_next_cluster(FileSystem* fs, uint32_t current_cluster, uint32_t next_cluster)
{
    if (current_cluster >= 2 && current_cluster < fs->total_clusters) {
        fs->fat_cache[current_cluster] = next_cluster;
    }
}

uint8_t calculate_lfn_checksum(const uint8_t* shortname)
{
    uint8_t sum = 0;
    for (int i = 0; i < 11; i++) {
        sum = ((sum & 1) << 7) + (sum >> 1) + shortname[i];
    }
    return sum;
}

void generate_short_name(const char* longname, uint8_t* shortname)
{
    // Initialize shortname with spaces
    memset(shortname, ' ', 11);

    // Find the position of the first dot (if any)
    const char* dot = strchr(longname, '.');
    size_t name_length = dot ? (dot - longname) : strlen(longname);

    // Copy name part (up to 8 characters)
    int j = 0;
    for (size_t i = 0; i < name_length && j < 8; i++) {
        // Skip spaces in the name
        if (longname[i] == ' ') {
            continue;
        }
        shortname[j++] = toupper(longname[i]);
    }

    // Handle extension if present
    if (dot && dot[1] != '\0') {
        // Copy extension (up to 3 characters)
        j = 8; // Start at the extension position
        for (size_t i = 1; dot[i] != '\0' && (j - 8) < 3; i++) {
            if (dot[i] == ' ') {
                continue;
            }
            shortname[j++] = toupper(dot[i]);
        }
    }
}

uint32_t cluster_to_sector(FileSystem* fs, uint32_t cluster)
{
    return fs->data_start_sector + (cluster - 2) * fs->boot_sector_cache.sectors_per_cluster;
}

void read_sector(FileSystem* fs, uint32_t sector, void* buffer)
{
    // Use ATA driver to read from physical disk
    if (ata_read_sectors(sector, 1, buffer) != 0) {
        // Initialize buffer to zeros on error
        memset(buffer, 0, SECTOR_SIZE);
    }
}

void write_sector(FileSystem* fs, uint32_t sector, const void* buffer)
{
    // Use ATA driver to write to physical disk
    ata_write_sectors(sector, 1, buffer);
}

BOOL create_file(FileSystem* fs, const char* path, const char* name)
{
    char directory[MAX_PATH];
    char filename[MAX_FILENAME];
    if (!parse_path(path, directory, filename))
    {
        return false;
    }
    // Check for invalid characters in filename
    const char* invalid_chars = "\\/:*?\"<>|";
    if (strpbrk(name, invalid_chars) != NULL)
    {
        return false;
    }

    if (strlen(name) > MAX_FILENAME - 1)
    {
        return false;
    }
    if (strlen(name) == 0)
    {
        return false;
    }
    // Find parent directory
    DirEntry parent_entry;
    uint32_t parent_cluster = fs->boot_sector_cache.root_cluster;
    uint32_t parent_offset = 0;

    if (strlen(directory) > 0)
    {
        if (!find_directory_entry(fs, directory, &parent_entry, &parent_cluster, &parent_offset))
        {
            return false;
        }
        parent_cluster = ((uint32_t)parent_entry.first_cluster_high << 16) | parent_entry.first_cluster_low;
    }

    // Check if a file/directory with this name already exists
    if (!is_name_unique(fs, parent_cluster, name))
    {
        return false;
    }

    // Generate short name
    uint8_t shortname[11];
    generate_short_name(name, shortname);
    // Calculate needed directory entries (LFN + regular)
    size_t name_len = strlen(name);
    // Regular entry + LFN entries
    uint32_t needed_entries = 1 + (name_len + 12) / 13;

    // Find space in directory
    uint32_t entry_offset;
    if (!find_free_directory_space(fs, parent_cluster, needed_entries, &entry_offset))
    {
        return false;
    }

    // Create LFN entries
    create_lfn_entries(fs, parent_cluster, &entry_offset, name, shortname);

    // Create regular entry
    uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
    uint32_t offset = entry_offset % SECTOR_SIZE;
    char buffer[SECTOR_SIZE];
    read_sector(fs, sector, buffer);

    DirEntry* entry = (DirEntry*)(buffer + offset);
    memset(entry, 0, sizeof(DirEntry));

    memcpy(entry->name, shortname, 11);
    entry->attributes = 0x20;

    // Allocate first cluster
    uint32_t first_cluster = allocate_cluster(fs);
    if (!first_cluster)
    {
        return false;
    }

    entry->first_cluster_high = first_cluster >> 16;
    entry->first_cluster_low = first_cluster & 0xFFFF;
    entry->file_size = 0;

    write_sector(fs, sector, buffer);

    return true;
}

BOOL is_name_unique(FileSystem* fs, uint32_t dir_cluster, const char* name)
{
    char buffer[SECTOR_SIZE];
    uint32_t current_cluster = dir_cluster;
    char full_name[MAX_FILENAME] = { 0 };
    int lfn_entries = 0;
    uint16_t lfn_name[MAX_FILENAME] = { 0 };
    int lfn_pos = 0;

    while (current_cluster < EOC_MARKER)
    {
        uint32_t sector = cluster_to_sector(fs, current_cluster);

        for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster; i++) {
            read_sector(fs, sector + i, buffer);
            DirEntry* dir = (DirEntry*)buffer;

            for (int j = 0; j < SECTOR_SIZE / sizeof(DirEntry); j++)
            {
                if (dir[j].name[0] == 0)
                {
                    // End of directory
                    return true;
                }

                if (dir[j].name[0] == 0xE5)
                {
                    // Deleted entry
                    continue;
                }

                if (dir[j].attributes == 0x0F)
                {
                    // LFN entry
                    LFNEntry* lfn = (LFNEntry*)&dir[j];
                    int name_offset = ((lfn->sequence_number & 0x1F) - 1) * 13;

                    // Copy name parts
                    for (int k = 0; k < 5; k++)
                        if (lfn->name1[k]) lfn_name[name_offset + k] = lfn->name1[k];
                    for (int k = 0; k < 6; k++)
                        if (lfn->name2[k]) lfn_name[name_offset + k + 5] = lfn->name2[k];
                    for (int k = 0; k < 2; k++)
                        if (lfn->name3[k]) lfn_name[name_offset + k + 11] = lfn->name3[k];

                    if (lfn->sequence_number & 0x40)
                    {
                        // Last LFN entry
                        int k;
                        for (k = 0; k < MAX_FILENAME - 1 && lfn_name[k]; k++)
                        {
                            full_name[k] = (char)lfn_name[k];
                        }
                        full_name[k] = '\0';
                    }
                }
                else
                {
                    // Regular entry
                    if (full_name[0] && _stricmp(full_name, name) == 0)
                    {
                        return false;
                    }
                    // Clear LFN buffer
                    memset(full_name, 0, sizeof(full_name));
                    memset(lfn_name, 0, sizeof(lfn_name));
                }
            }
        }

        current_cluster = get_next_cluster(fs, current_cluster);
    }

    return true;
}

BOOL create_directory(FileSystem* fs, const char* path, const char* name)
{
    char directory[MAX_PATH];
    char filename[MAX_FILENAME];

    if (!parse_path(path, directory, filename)) {
        return false;
    }

    // Find parent directory
    DirEntry parent_entry;
    uint32_t parent_cluster = fs->boot_sector_cache.root_cluster;
    uint32_t parent_offset = 0;

    if (strlen(directory) > 0) {
        if (!find_directory_entry(fs, directory, &parent_entry, &parent_cluster, &parent_offset)) {
            return false;
        }
        parent_cluster = ((uint32_t)parent_entry.first_cluster_high << 16) | parent_entry.first_cluster_low;
    }

    // Check name uniqueness
    if (!is_name_unique(fs, parent_cluster, name)) {
        return false;
    }

    // Allocate cluster for directory contents
    uint32_t dir_cluster = allocate_cluster(fs);
    if (!dir_cluster) {
        return false;
    }

    // Generate short name
    uint8_t shortname[11];
    generate_short_name(name, shortname);
    // Calculate needed directory entries
    size_t name_len = strlen(name);
    uint32_t needed_entries = 1 + (name_len + 12) / 13;

    // Find space in parent directory
    uint32_t entry_offset;
    if (!find_free_directory_space(fs, parent_cluster, needed_entries, &entry_offset)) {
        free_cluster(fs, dir_cluster);
        return false;
    }

    // Create LFN entries
    create_lfn_entries(fs, parent_cluster, &entry_offset, name, shortname);

    // Create directory entry
    uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
    uint32_t offset = entry_offset % SECTOR_SIZE;
    char buffer[SECTOR_SIZE];
    read_sector(fs, sector, buffer);

    DirEntry* entry = (DirEntry*)(buffer + offset);
    memset(entry, 0, sizeof(DirEntry));

    memcpy(entry->name, shortname, 11);
    entry->attributes = 0x10;  // Directory attribute
    entry->last_access_date = entry->create_date;
    entry->first_cluster_high = dir_cluster >> 16;
    entry->first_cluster_low = dir_cluster & 0xFFFF;

    write_sector(fs, sector, buffer);

    // Initialize directory contents
    memset(buffer, 0, SECTOR_SIZE);
    DirEntry* dot_entries = (DirEntry*)buffer;

    // "." entry
    memset(dot_entries[0].name, ' ', 11);
    dot_entries[0].name[0] = '.';
    dot_entries[0].attributes = 0x10;
    dot_entries[0].first_cluster_high = dir_cluster >> 16;
    dot_entries[0].first_cluster_low = dir_cluster & 0xFFFF;
    dot_entries[0].create_date = entry->create_date;
    dot_entries[0].create_time = entry->create_time;

    // ".." entry
    memset(dot_entries[1].name, ' ', 11);
    dot_entries[1].name[0] = '.';
    dot_entries[1].name[1] = '.';
    dot_entries[1].attributes = 0x10;
    dot_entries[1].first_cluster_high = parent_cluster >> 16;
    dot_entries[1].first_cluster_low = parent_cluster & 0xFFFF;
    dot_entries[1].create_date = entry->create_date;
    dot_entries[1].create_time = entry->create_time;

    write_sector(fs, cluster_to_sector(fs, dir_cluster), buffer);

    return true;
}

BOOL delete_file(FileSystem* fs, const char* path)
{

    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    // Find the file entry
    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset))
    {
        return false;
    }

    uint32_t first_cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;

    // Check if it's a directory and not empty
    if (entry.attributes & 0x10)
    {
        uint32_t dir_cluster = first_cluster;
        char buffer[SECTOR_SIZE];
        uint32_t sector = cluster_to_sector(fs, dir_cluster);
        read_sector(fs, sector, buffer);
        DirEntry* dir = (DirEntry*)buffer;

        // Skip "." and ".." entries
        int entries_found = 0;
        for (int i = 2; i < SECTOR_SIZE / sizeof(DirEntry); i++)
        {
            if (dir[i].name[0] == 0) {
                break;
            }

            if (dir[i].name[0] != 0xE5) // Not deleted
            {
                entries_found++;
            }
        }

        if (entries_found > 0) {
            return false;
        }
    }

    // Mark entry as deleted
    uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
    uint32_t offset = entry_offset % SECTOR_SIZE;

    char buffer[SECTOR_SIZE];
    read_sector(fs, sector, buffer);

    // Find and mark LFN entries as deleted
    int lfn_entries = 0;
    uint32_t current_offset = offset;

    while (current_offset > 0)
    {
        current_offset -= sizeof(DirEntry);
        DirEntry* prev = (DirEntry*)(buffer + (current_offset % SECTOR_SIZE));

        if (prev->attributes != 0x0F) {
            break;
        }

        prev->name[0] = 0xE5;
        lfn_entries++;
    }

    // Mark main entry as deleted
    DirEntry* main_entry = (DirEntry*)(buffer + (offset % SECTOR_SIZE));
    main_entry->name[0] = 0xE5;

    write_sector(fs, sector, buffer);

    // Free cluster chain
    uint32_t cluster = first_cluster;
    int clusters_freed = 0;

    while (cluster < EOC_MARKER)
    {
        uint32_t next = get_next_cluster(fs, cluster);
        free_cluster(fs, cluster);
        cluster = next;
        clusters_freed++;
    }
    return true;
}

BOOL read_file(FileSystem* fs, const char* path, void* buffer, size_t* size)
{
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    // Find the file entry
    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset)) {
        return false;
    }

    // Check if it's a directory
    if (entry.attributes & 0x10) {
        return false;
    }

    // Check buffer size
    if (*size < entry.file_size) {
        *size = entry.file_size;
        return false;
    }

    *size = entry.file_size;
    if (*size == 0) {
        return true;
    }

    // Read cluster chain
    uint32_t cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;
    uint8_t* buf_ptr = (uint8_t*)buffer;
    size_t remaining = *size;
    char sector_buffer[SECTOR_SIZE];

    while (cluster < EOC_MARKER && remaining > 0) {
        uint32_t sector = cluster_to_sector(fs, cluster);

        for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster && remaining > 0; i++) {
            read_sector(fs, sector + i, sector_buffer);
            size_t copy_size = (remaining < SECTOR_SIZE) ? remaining : SECTOR_SIZE;
            memcpy(buf_ptr, sector_buffer, copy_size);
            buf_ptr += copy_size;
            remaining -= copy_size;
        }

        cluster = get_next_cluster(fs, cluster);
    }

    return true;
}

BOOL write_file(FileSystem* fs, const char* path, const void* buffer, size_t size)
{
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;
    BOOL file_exists = find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset);

    if (file_exists) {
        // Delete existing file
        if (!delete_file(fs, path)) {
            return false;
        }
    }

    // Create new file
    char directory[MAX_PATH];
    char filename[MAX_FILENAME];
    if (!parse_path(path, directory, filename)) {
        return false;
    }

    if (!create_file(fs, directory, filename)) {
        return false;
    }

    // Find the newly created file
    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset)) {
        return false;
    }

    // Allocate clusters and write data
    uint32_t current_cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;
    const uint8_t* buf_ptr = (const uint8_t*)buffer;
    size_t remaining = size;
    char sector_buffer[SECTOR_SIZE];

    while (remaining > 0) {
        uint32_t sector = cluster_to_sector(fs, current_cluster);

        for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster && remaining > 0; i++) {
            size_t copy_size = (remaining < SECTOR_SIZE) ? remaining : SECTOR_SIZE;
            memset(sector_buffer, 0, SECTOR_SIZE);
            memcpy(sector_buffer, buf_ptr, copy_size);
            write_sector(fs, sector + i, sector_buffer);
            buf_ptr += copy_size;
            remaining -= copy_size;
        }

        if (remaining > 0) {
            uint32_t next_cluster = allocate_cluster(fs);
            if (!next_cluster) {
                // Failed to allocate cluster - cleanup
                delete_file(fs, path);
                return false;
            }
            set_next_cluster(fs, current_cluster, next_cluster);
            current_cluster = next_cluster;
        }
    }

    // Update file size
    uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
    uint32_t offset = entry_offset % SECTOR_SIZE;
    read_sector(fs, sector, sector_buffer);
    DirEntry* dir_entry = (DirEntry*)(sector_buffer + offset);
    dir_entry->file_size = size;

    write_sector(fs, sector, sector_buffer);

    return true;
}

BOOL parse_path(const char* path, char* directory, char* filename)
{
    const char* last_slash = strrchr(path, '/');
    if (!last_slash)
    {
        // No directory part
        strcpy(directory, "");
        strcpy(filename, path);
    }
    else
    {
        size_t dir_len = last_slash - path;
        strncpy(directory, path, dir_len);
        directory[dir_len] = '\0';
        strcpy(filename, last_slash + 1);
    }
    return true;
}

BOOL find_directory_entry(FileSystem* fs, const char* path, DirEntry* entry, uint32_t* parent_cluster, uint32_t* entry_offset)
{
    uint32_t current_cluster = fs->boot_sector_cache.root_cluster;
    char buffer[SECTOR_SIZE];
    char temp_path[MAX_PATH];
    strcpy(temp_path, path);


    char* token = strtok(temp_path, "/");
    while (token) {
        BOOL found = false;
        uint32_t current_offset = 0;


        while (!found) {
            uint32_t sector = cluster_to_sector(fs, current_cluster);

            for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster; i++) {
                read_sector(fs, sector + i, buffer);
                DirEntry* dir = (DirEntry*)buffer;

                for (int j = 0; j < SECTOR_SIZE / sizeof(DirEntry); j++) {
                    if (dir[j].name[0] == 0) {
                        // End of directory
                        return false;
                    }

                    if (dir[j].name[0] == 0xE5) {
                        // Deleted entry
                        continue;
                    }

                    // Check if it's an LFN entry
                    if (dir[j].attributes == 0x0F) {
                        continue;
                    }

                    // Compare name
                    char name[13];
                    int name_idx = 0;
                    for (int k = 0; k < 8 && dir[j].name[k] != ' '; k++) {
                        name[name_idx++] = dir[j].name[k];
                    }
                    if (dir[j].ext[0] != ' ') {
                        name[name_idx++] = '.';
                        for (int k = 0; k < 3 && dir[j].ext[k] != ' '; k++) {
                            name[name_idx++] = dir[j].ext[k];
                        }
                    }
                    name[name_idx] = '\0';

                    // Create comparison name in the case of long name
                    uint8_t shortname[11];
                    generate_short_name(token, shortname);
                    char formatted_shortname[13];
                    format_shortname(shortname, formatted_shortname);

                    if (_stricmp(name, formatted_shortname) == 0) {
                        memcpy(entry, &dir[j], sizeof(DirEntry));
                        *parent_cluster = current_cluster;
                        *entry_offset = current_offset + j * sizeof(DirEntry);
                        found = true;
                        break;
                    }
                }
                current_offset += SECTOR_SIZE;
                if (found)
                    break;
            }

            if (!found) {
                uint32_t next = get_next_cluster(fs, current_cluster);
                if (next >= EOC_MARKER) {
                    break;
                }
                current_cluster = next;
            }
        }

        if (!found) {
            return false;
        }

        // Move to next token
        token = strtok(NULL, "/");
        if (token) {
            // If there are more path components, current entry must be a directory
            if (!(entry->attributes & 0x10)) {
                return false;
            }
            current_cluster = ((uint32_t)entry->first_cluster_high << 16) | entry->first_cluster_low;
        }
    }
    return true;
}

BOOL find_free_directory_space(FileSystem* fs, uint32_t cluster, uint32_t needed_entries, uint32_t* offset)
{
    char buffer[SECTOR_SIZE];
    uint32_t current_offset = 0;
    uint32_t consecutive_free = 0;

    while (cluster < EOC_MARKER)
    {
        uint32_t sector = cluster_to_sector(fs, cluster);
        for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster; i++)
        {
            read_sector(fs, sector + i, buffer);
            DirEntry* dir = (DirEntry*)buffer;

            for (int j = 0; j < SECTOR_SIZE / sizeof(DirEntry); j++)
            {
                if (dir[j].name[0] == 0 || dir[j].name[0] == 0xE5)
                {
                    if (consecutive_free == 0)
                    {
                        *offset = current_offset + j * sizeof(DirEntry);
                    }
                    consecutive_free++;
                    if (consecutive_free >= needed_entries)
                    {
                        return true;
                    }
                }
                else
                {
                    consecutive_free = 0;
                }
            }
            current_offset += SECTOR_SIZE;
        }

        uint32_t next_cluster = get_next_cluster(fs, cluster);
        if (next_cluster >= EOC_MARKER)
        {
            // Need to allocate new cluster
            uint32_t new_cluster = allocate_cluster(fs);
            if (!new_cluster) return false;
            set_next_cluster(fs, cluster, new_cluster);

            // Initialize the new cluster with zeros
            char zero_buffer[SECTOR_SIZE] = {0};
            uint32_t new_sector = cluster_to_sector(fs, new_cluster);
            for (int i = 0; i < fs->boot_sector_cache.sectors_per_cluster; i++) {
                write_sector(fs, new_sector + i, zero_buffer);
            }

            cluster = new_cluster;
        }
        else {
            cluster = next_cluster;
        }
    }

    return false;
}

void create_lfn_entries(FileSystem* fs, uint32_t cluster, uint32_t* offset, const char* name, uint8_t* shortname)
{
    size_t name_len = strlen(name);
    int num_lfn_entries = (name_len + 12) / 13;  // 13 characters per LFN entry
    uint8_t checksum = calculate_lfn_checksum(shortname);

    char buffer[SECTOR_SIZE];
    uint32_t current_sector = cluster_to_sector(fs, cluster) + (*offset / SECTOR_SIZE);
    uint32_t sector_offset = *offset % SECTOR_SIZE;

    for (int i = num_lfn_entries; i > 0; i--)
    {
        read_sector(fs, current_sector, buffer);

        LFNEntry* lfn = (LFNEntry*)(buffer + sector_offset);
        memset(lfn, 0, sizeof(LFNEntry));

        lfn->sequence_number = (i == num_lfn_entries ? 0x40 : 0) | i;
        lfn->attributes = 0x0F;
        lfn->checksum = checksum;
        lfn->first_cluster = 0;

        // Fill name parts
        int name_offset = (i - 1) * 13;
        for (int j = 0; j < 5 && name_offset + j < name_len; j++)
        {
            lfn->name1[j] = name[name_offset + j];
        }
        for (int j = 0; j < 6 && name_offset + j + 5 < name_len; j++)
        {
            lfn->name2[j] = name[name_offset + j + 5];
        }
        for (int j = 0; j < 2 && name_offset + j + 11 < name_len; j++)
        {
            lfn->name3[j] = name[name_offset + j + 11];
        }

        write_sector(fs, current_sector, buffer);

        sector_offset += sizeof(LFNEntry);
        if (sector_offset >= SECTOR_SIZE)
        {
            sector_offset = 0;
            current_sector++;
        }
    }

    *offset += num_lfn_entries * sizeof(LFNEntry);
}

BOOL rename_file(FileSystem* fs, const char* old_path, const char* new_name)
{
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    // Find the existing file/directory
    if (!find_directory_entry(fs, old_path, &entry, &parent_cluster, &entry_offset))
    {
        return false;
    }

    // Check for invalid characters in new name
    const char* invalid_chars = "\\/:*?\"<>|";
    if (strpbrk(new_name, invalid_chars) != NULL)
    {
        return false;
    }

    // Check new name length
    if (strlen(new_name) > MAX_FILENAME - 1)
    {
        return false;
    }

    // Check if new name already exists in the same directory
    if (!is_name_unique(fs, parent_cluster, new_name))
    {
        return false;
    }

    // Generate new short name
    uint8_t new_shortname[11];
    generate_short_name(new_name, new_shortname);

    // Calculate needed entries for new name
    size_t new_name_len = strlen(new_name);
    uint32_t needed_entries = 1 + (new_name_len + 12) / 13;

    // Read the sector containing the entry
    uint32_t sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
    uint32_t offset = entry_offset % SECTOR_SIZE;
    char buffer[SECTOR_SIZE];
    read_sector(fs, sector, buffer);

    // Delete old LFN entries
    uint32_t current_offset = offset;
    while (current_offset > 0)
    {
        current_offset -= sizeof(DirEntry);
        DirEntry* prev = (DirEntry*)(buffer + current_offset);
        if (prev->attributes != 0x0F)
            break;
        prev->name[0] = 0xE5;
    }

    // Find space for new entries
    uint32_t new_offset;
    if (!find_free_directory_space(fs, parent_cluster, needed_entries, &new_offset))
    {
        return false;
    }

    // Create new LFN entries
    create_lfn_entries(fs, parent_cluster, &new_offset, new_name, new_shortname);

    // Update the main directory entry
    DirEntry* main_entry = (DirEntry*)(buffer + offset);
    memcpy(main_entry->name, new_shortname, 11);

    // Write the changes back to disk
    write_sector(fs, sector, buffer);

    return true;
}

BOOL modify_file(FileSystem* fs, const char* path, const void* buffer, size_t offset, size_t size)
{
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    // Find the file
    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset))
    {
        return false;
    }

    // Check if it's a directory
    if (entry.attributes & 0x10)
    {
        return false;
    }

    uint32_t current_size = entry.file_size;
    uint32_t new_size = (offset + size > current_size) ? offset + size : current_size;

    // Get first cluster
    uint32_t cluster = ((uint32_t)entry.first_cluster_high << 16) | entry.first_cluster_low;
    if (cluster == 0 && new_size > 0)
    {
        cluster = allocate_cluster(fs);
        if (!cluster) return false;
        entry.first_cluster_high = cluster >> 16;
        entry.first_cluster_low = cluster & 0xFFFF;
    }

    // Skip to the target cluster
    uint32_t cluster_size = fs->boot_sector_cache.sectors_per_cluster * SECTOR_SIZE;
    uint32_t target_cluster = offset / cluster_size;
    uint32_t current_cluster = cluster;

    for (uint32_t i = 0; i < target_cluster && current_cluster < EOC_MARKER; i++)
    {
        uint32_t next = get_next_cluster(fs, current_cluster);
        if (next >= EOC_MARKER)
        {
            // Need to allocate new cluster
            next = allocate_cluster(fs);
            if (!next)
                return false;
            set_next_cluster(fs, current_cluster, next);
        }
        current_cluster = next;
    }

    if (current_cluster >= EOC_MARKER)
    {
        return false;
    }

    // Write the data
    const uint8_t* buf_ptr = (const uint8_t*)buffer;
    size_t remaining = size;
    uint32_t cluster_offset = offset % cluster_size;
    char sector_buffer[SECTOR_SIZE];

    while (remaining > 0)
    {
        uint32_t sector = cluster_to_sector(fs, current_cluster);
        uint32_t sector_offset = cluster_offset % SECTOR_SIZE;
        uint32_t sector_num = cluster_offset / SECTOR_SIZE;

        // Read existing sector
        read_sector(fs, sector + sector_num, sector_buffer);

        // Modify sector data
        size_t copy_size = SECTOR_SIZE - sector_offset;
        if (copy_size > remaining)
            copy_size = remaining;

        memcpy(sector_buffer + sector_offset, buf_ptr, copy_size);
        write_sector(fs, sector + sector_num, sector_buffer);

        buf_ptr += copy_size;
        remaining -= copy_size;
        cluster_offset += copy_size;

        // Move to next cluster if needed
        if (cluster_offset >= cluster_size && remaining > 0)
        {
            uint32_t next = get_next_cluster(fs, current_cluster);
            if (next >= EOC_MARKER)
            {
                next = allocate_cluster(fs);
                if (!next)
                    return false;
                set_next_cluster(fs, current_cluster, next);
            }
            current_cluster = next;
            cluster_offset = 0;
        }
    }

    // Update file size if needed
    if (new_size != current_size)
    {
        uint32_t dir_sector = cluster_to_sector(fs, parent_cluster) + (entry_offset / SECTOR_SIZE);
        uint32_t dir_offset = entry_offset % SECTOR_SIZE;

        read_sector(fs, dir_sector, sector_buffer);
        DirEntry* dir_entry = (DirEntry*)(sector_buffer + dir_offset);
        dir_entry->file_size = new_size;
        write_sector(fs, dir_sector, sector_buffer);
    }

    return true;
}

BOOL append_to_file(FileSystem* fs, const char* path, const void* buffer, size_t size)
{
    DirEntry entry;
    uint32_t parent_cluster;
    uint32_t entry_offset;

    if (!find_directory_entry(fs, path, &entry, &parent_cluster, &entry_offset))
    {
        return false;
    }

    return modify_file(fs, path, buffer, entry.file_size, size);
}

