/*
 * scan.c — Directory traversal and file discovery
 *
 * Uses opendir/readdir for portable directory scanning.
 * Uses lstat to avoid following symlinks.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

/* Enable POSIX extensions (lstat, etc.) on strict C99 compilers */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

/* Platform-specific handling */
#ifdef _WIN32
#define lstat stat  /* Windows doesn't have lstat, use stat */
#else
#include <unistd.h>  /* POSIX: declares lstat() */
#endif

#include "dupfind.h"

/**
 * Build a path by joining directory and filename.
 * Returns heap-allocated string, caller must free.
 */
static char *join_path(const char *dir, const char *name)
{
    size_t dir_len = strlen(dir);
    size_t name_len = strlen(name);
    size_t total_len;
    char *result;
    int needs_sep;

    /* Check if we need a separator */
    needs_sep = (dir_len > 0 && dir[dir_len - 1] != '/' && dir[dir_len - 1] != '\\');
    
    total_len = dir_len + (needs_sep ? 1 : 0) + name_len + 1;
    result = malloc(total_len);
    if (result == NULL) {
        return NULL;
    }

    memcpy(result, dir, dir_len);
    if (needs_sep) {
        result[dir_len] = '/';
        memcpy(result + dir_len + 1, name, name_len + 1);
    } else {
        memcpy(result + dir_len, name, name_len + 1);
    }

    return result;
}

/**
 * Scan a directory recursively.
 * Returns 0 on success, -1 on error.
 */
static int scan_directory(const char *dir_path, struct file_list *list,
                          const struct options *opts)
{
    DIR *dir;
    struct dirent *entry;

    dir = opendir(dir_path);
    if (dir == NULL) {
        err_errno("cannot open directory '%s'", dir_path);
        return 0;  /* Warn and continue, don't fail */
    }

    while ((entry = readdir(dir)) != NULL) {
        char *full_path;
        struct stat st;

        /* Skip . and .. */
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        /* Build full path */
        full_path = join_path(dir_path, entry->d_name);
        if (full_path == NULL) {
            err_msg("failed to allocate memory for path");
            closedir(dir);
            return -1;
        }

        /* Get file info (use lstat to not follow symlinks) */
        if (lstat(full_path, &st) != 0) {
            err_errno("cannot stat '%s'", full_path);
            free(full_path);
            continue;  /* Warn and continue */
        }

        if (S_ISREG(st.st_mode)) {
            /* Regular file — add to list */
            if (file_list_add(list, full_path, (uint64_t)st.st_size) != 0) {
                closedir(dir);
                return -1;
            }
            /* Note: full_path ownership transferred to list */
        } else if (S_ISDIR(st.st_mode) && opts->recursive) {
            /* Directory — recurse if -r flag set */
            int rc = scan_directory(full_path, list, opts);
            free(full_path);
            if (rc != 0) {
                closedir(dir);
                return -1;
            }
        } else {
            /* Symlink, device, etc. — skip */
            free(full_path);
        }
    }

    closedir(dir);
    return 0;
}

int scan_path(const char *path, struct file_list *list, const struct options *opts)
{
    struct stat st;
    char *path_copy;

    /* Get file info */
    if (lstat(path, &st) != 0) {
        err_errno("cannot access '%s'", path);
        return 0;  /* Warn and continue */
    }

    if (S_ISREG(st.st_mode)) {
        /* Regular file — add to list */
        path_copy = malloc(strlen(path) + 1);
        if (path_copy == NULL) {
            err_msg("failed to allocate memory for path");
            return -1;
        }
        strcpy(path_copy, path);

        if (file_list_add(list, path_copy, (uint64_t)st.st_size) != 0) {
            free(path_copy);
            return -1;
        }
    } else if (S_ISDIR(st.st_mode)) {
        if (opts->recursive) {
            return scan_directory(path, list, opts);
        } else {
            /* Directory without -r: skip silently */
        }
    } else {
        /* Symlink, device, etc. — skip silently */
    }

    return 0;
}
