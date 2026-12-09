/* Stand-alone benchmark host only. No dependency on the aUILib runtime. */
#pragma once
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

typedef struct {
    char source[4096], output[4096];
    char lines[128][256];
    int count, error;
} Scan;

static void scan_paths(Scan *job) {
    struct stat info;
    DIR *dir = opendir(job->source);
    if (!dir) {
        job->error = 1;
        return;
    }
    if (stat(job->output, &info) || !S_ISDIR(info.st_mode)) {
        job->error = 2;
    } else {
        while (job->count < 128) {
            errno = 0;
            struct dirent *item = readdir(dir);
            if (!item) {
                if (errno) job->error = 1;
                break;
            }
            const char *name = item->d_name;
            if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
            snprintf(job->lines[job->count++], sizeof job->lines[0], "%s", name);
        }
    }
    closedir(dir);
}

static void report_scan(const Scan *job) {
    printf("INPUT [%s] [%s]\n", job->source, job->output);
    for (int i = 0; i < job->count; i++) printf("ITEM [%s]\n", job->lines[i]);
    printf("DONE count=%d error=%d\n", job->count, job->error);
    fflush(stdout);
}
