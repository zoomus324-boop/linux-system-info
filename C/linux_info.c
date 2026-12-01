#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <string.h>
#include <sys/statvfs.h>#define _DEFAULT_SOURCE
#include <sys/sysinfo.h>


int main(void) {

    // M1 — Hostname
    char hostname[256];

    if (gethostname(hostname, sizeof(hostname)) == -1) {
        perror("gethostname");
        return 1;
    }

    hostname[sizeof(hostname) - 1] = '\0';

    printf("Hostname: %s\n", hostname);


    // M2 — Kernel Information
    struct utsname kernel_info;

    if (uname(&kernel_info) == -1) {
        perror("uname");
        return 1;
    }

    printf("\n[ KERNEL INFORMATION ]\n");
    printf("Kernel Name    : %s\n", kernel_info.sysname);
    printf("Kernel Release : %s\n", kernel_info.release);
    printf("Architecture   : %s\n", kernel_info.machine);


    // Shared buffer — used by M3 and M4
    char line[512];


    // M3 — OS Distribution
    char os_name[256];

    FILE *os_file = fopen("/etc/os-release", "r");

    if (os_file == NULL) {
        perror("fopen /etc/os-release");
        return 1;
    }

    int found = 0;

    while (fgets(line, sizeof(line), os_file) != NULL) {

        if (strncmp(line, "PRETTY_NAME=", 12) == 0) {

            char *value = line + 12;

            value[strcspn(value, "\r\n")] = '\0';

            size_t length = strlen(value);

            if (length >= 2 && value[0] == '"' && value[length - 1] == '"') {
                value[length - 1] = '\0';
                value++;
            }

            snprintf(os_name, sizeof(os_name), "%s", value);

            found = 1;
            break;
        }
    }

    fclose(os_file);

    if (!found) {
        fprintf(stderr, "OS distribution information not found.\n");
        return 1;
    }

    printf("\n[ OS DISTRIBUTION ]\n");
    printf("Operating System : %s\n", os_name);


    // M4 — CPU Information
    char cpu_model[256];

    FILE *cpu_file = fopen("/proc/cpuinfo", "r");

    if (cpu_file == NULL) {
        perror("fopen /proc/cpuinfo");
        return 1;
    }

    int model_found = 0;

    while (fgets(line, sizeof(line), cpu_file) != NULL) {

        if (strncmp(line, "model name", 10) == 0) {

            char *value = strchr(line, ':');

            if (value != NULL) {
                value++;

                while (*value == ' ' || *value == '\t') {
                    value++;
                }

                value[strcspn(value, "\r\n")] = '\0';

                snprintf(cpu_model, sizeof(cpu_model), "%s", value);

                model_found = 1;
                break;
            }
        }
    }

    fclose(cpu_file);

    if (!model_found) {
        fprintf(stderr, "CPU model information not found.\n");
        return 1;
    }

    long logical_cores = sysconf(_SC_NPROCESSORS_ONLN);

    if (logical_cores == -1) {
        perror("sysconf");
        return 1;
    }

    printf("\n[ CPU INFORMATION ]\n");
    printf("CPU Model     : %s\n", cpu_model);
    printf("Logical Cores : %ld\n", logical_cores);

    // M5 — Memory Information

unsigned long long mem_total_kb = 0;
unsigned long long mem_available_kb = 0;
unsigned long long mem_used_kb = 0;

int mem_total_found = 0;
int mem_available_found = 0;

FILE *mem_file = fopen("/proc/meminfo", "r");

if (mem_file == NULL) {
    perror("fopen /proc/meminfo");
    return 1;
}

while (fgets(line, sizeof(line), mem_file) != NULL) {

    if (sscanf(line, "MemTotal: %llu kB", &mem_total_kb) == 1) {
        mem_total_found = 1;
    }
    else if (sscanf(line, "MemAvailable: %llu kB", &mem_available_kb) == 1) {
        mem_available_found = 1;
    }

    if (mem_total_found && mem_available_found) {
        break;
    }
}

fclose(mem_file);

if (!mem_total_found || !mem_available_found) {
    fprintf(stderr, "Memory information not found.\n");
    return 1;
}

if (mem_available_kb > mem_total_kb) {
    fprintf(stderr, "Invalid memory information.\n");
    return 1;
}

mem_used_kb = mem_total_kb - mem_available_kb;

double total_gib = mem_total_kb / (1024.0 * 1024.0);
double used_gib = mem_used_kb / (1024.0 * 1024.0);
double available_gib = mem_available_kb / (1024.0 * 1024.0);

printf("\n[ MEMORY INFORMATION ]\n");
printf("Total RAM     : %.1f GiB\n", total_gib);
printf("Used RAM      : %.1f GiB\n", used_gib);
printf("Available RAM : %.1f GiB\n", available_gib);

// M6 — Disk Information

struct statvfs disk_info;

if (statvfs("/", &disk_info) == -1) {
    perror("statvfs");
    return 1;
}

unsigned long long block_size = disk_info.f_frsize;

if (block_size == 0) {
    block_size = disk_info.f_bsize;
}

if (block_size == 0) {
    fprintf(stderr, "Invalid filesystem block size.\n");
    return 1;
}

if (disk_info.f_bfree > disk_info.f_blocks) {
    fprintf(stderr, "Invalid filesystem information.\n");
    return 1;
}

unsigned long long disk_total_bytes =
    (unsigned long long)disk_info.f_blocks * block_size;

unsigned long long disk_used_bytes =
    (unsigned long long)(disk_info.f_blocks - disk_info.f_bfree) * block_size;

unsigned long long disk_available_bytes =
    (unsigned long long)disk_info.f_bavail * block_size;

double disk_total_gib = disk_total_bytes / (1024.0 * 1024.0 * 1024.0);
double disk_used_gib = disk_used_bytes / (1024.0 * 1024.0 * 1024.0);
double disk_available_gib = disk_available_bytes / (1024.0 * 1024.0 * 1024.0);

printf("\n[ DISK INFORMATION ]\n");
printf("Filesystem      : /\n");
printf("Total Space     : %.1f GiB\n", disk_total_gib);
printf("Used Space      : %.1f GiB\n", disk_used_gib);
printf("Available Space : %.1f GiB\n", disk_available_gib);

// M7 — System Uptime

struct sysinfo system_info;

if (sysinfo(&system_info) == -1) {
    perror("sysinfo");
    return 1;
}

long uptime_seconds = system_info.uptime;

long uptime_hours = uptime_seconds / 3600;
long uptime_minutes = (uptime_seconds % 3600) / 60;

printf("\n[ SYSTEM UPTIME ]\n");
printf("Uptime : %02ldh %02ldm\n", uptime_hours, uptime_minutes);


    return 0;
}
