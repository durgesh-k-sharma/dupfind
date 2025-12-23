/*
 * dupfind.h — Public interfaces for dupfind
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#ifndef DUPFIND_H
#define DUPFIND_H

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * Constants
 * ============================================================================ */

#define DUPFIND_VERSION     "1.0.0"
#define DUPFIND_PROGNAME    "dupfind"

/* Exit codes (POSIX-style) */
#define EXIT_SUCCESS_CODE   0   /* Success (duplicates found or not) */
#define EXIT_RUNTIME_ERROR  1   /* Runtime error (I/O, allocation) */
#define EXIT_USAGE_ERROR    2   /* Usage error (invalid flags) */

/* Buffer sizes */
#define HASH_BUFFER_SIZE    8192    /* 8KB chunks for file hashing */
#define SHA256_DIGEST_SIZE  32      /* SHA-256 produces 32 bytes */
#define SHA256_HEX_SIZE     65      /* 64 hex chars + null terminator */

/* Initial capacities for dynamic arrays */
#define INITIAL_PATH_CAPACITY   64
#define INITIAL_GROUP_CAPACITY  16

/* ============================================================================
 * Data Structures
 * ============================================================================ */

/**
 * Parsed command-line options.
 * Ownership: Stack-allocated by main(), never freed.
 */
struct options {
    int recursive;      /* -r: Recursive directory traversal */
    int quiet;          /* -q: Quiet mode (only exit code) */
    int size_only;      /* -s: Size-only comparison (no hashing) */
};

/**
 * A single file entry with metadata.
 * Ownership: paths are heap-allocated, must be freed by caller.
 */
struct file_entry {
    char *path;                     /* Heap-allocated file path */
    uint64_t size;                  /* File size in bytes */
    char hash[SHA256_HEX_SIZE];     /* Hex-encoded SHA-256 (empty if not computed) */
    int hash_computed;              /* 1 if hash is valid, 0 otherwise */
};

/**
 * Dynamic array of file entries.
 * Ownership: Caller must call file_list_free() to release.
 */
struct file_list {
    struct file_entry *entries;     /* Heap-allocated array */
    size_t count;                   /* Number of entries */
    size_t capacity;                /* Allocated capacity */
};

/**
 * A group of duplicate files.
 * Ownership: paths point into file_list entries, not separately allocated.
 */
struct dup_group {
    char **paths;           /* Array of pointers to paths (not owned) */
    size_t count;           /* Number of files in this group */
    size_t capacity;        /* Allocated capacity */
};

/**
 * Collection of duplicate groups.
 * Ownership: Caller must call dup_result_free() to release.
 */
struct dup_result {
    struct dup_group *groups;   /* Heap-allocated array of groups */
    size_t count;               /* Number of groups */
    size_t capacity;            /* Allocated capacity */
};

/* ============================================================================
 * Error Reporting (error.c)
 * ============================================================================ */

/**
 * Print an error message to stderr with program name prefix.
 * Format: "dupfind: <message>\n"
 */
void err_msg(const char *fmt, ...);

/**
 * Print an error message with errno description.
 * Format: "dupfind: <message>: <strerror(errno)>\n"
 */
void err_errno(const char *fmt, ...);

/* ============================================================================
 * Input/Output Helpers (io.c)
 * ============================================================================ */

/**
 * Read file paths from stdin, one per line.
 * Returns 0 on success, -1 on error.
 * Caller owns the returned list and must call file_list_free().
 */
int read_paths_from_stdin(struct file_list *list);

/**
 * Read file paths from command-line arguments.
 * argc/argv should be post-getopt (optind already advanced).
 * Returns 0 on success, -1 on error.
 */
int read_paths_from_args(int argc, char **argv, struct file_list *list);

/* ============================================================================
 * Directory Scanning (scan.c)
 * ============================================================================ */

/**
 * Scan a path (file or directory) and add regular files to the list.
 * If opts->recursive is set, directories are traversed recursively.
 * Returns 0 on success, -1 on error.
 * Warns to stderr on permission errors but continues.
 */
int scan_path(const char *path, struct file_list *list, const struct options *opts);

/* ============================================================================
 * File Hashing (hash.c)
 * ============================================================================ */

/**
 * Compute SHA-256 hash of a file.
 * Writes hex-encoded hash to out_hash (must be SHA256_HEX_SIZE bytes).
 * Returns 0 on success, -1 on error.
 */
int hash_file(const char *path, char *out_hash);

/* ============================================================================
 * Data Structure Management (store.c)
 * ============================================================================ */

/**
 * Initialize a file list with default capacity.
 * Returns 0 on success, -1 on allocation failure.
 */
int file_list_init(struct file_list *list);

/**
 * Add a file entry to the list (takes ownership of path).
 * Returns 0 on success, -1 on allocation failure.
 */
int file_list_add(struct file_list *list, char *path, uint64_t size);

/**
 * Free all memory associated with a file list.
 */
void file_list_free(struct file_list *list);

/**
 * Find duplicate files in the list.
 * Groups files by size, then by hash (unless size_only is set).
 * Returns 0 on success, -1 on error.
 * Caller must call dup_result_free() on result.
 */
int find_duplicates(struct file_list *list, struct dup_result *result,
                    const struct options *opts);

/**
 * Free all memory associated with a duplicate result.
 */
void dup_result_free(struct dup_result *result);

/* ============================================================================
 * Output (io.c)
 * ============================================================================ */

/**
 * Print duplicate groups to stdout.
 * Format: one path per line, blank line between groups.
 */
void print_duplicates(const struct dup_result *result);

#endif /* DUPFIND_H */
