/*
 * main.c — Entry point and argument parsing
 *
 * Handles CLI using getopt, validates arguments, orchestrates
 * the duplicate finding workflow.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include "dupfind.h"

/* Long options for POSIX compatibility */
static struct option long_options[] = {
    {"help",    no_argument, NULL, 'h'},
    {"version", no_argument, NULL, 'V'},
    {NULL,      0,           NULL, 0}
};

static void print_usage(void)
{
    printf("dupfind — find duplicate files by content\n");
    printf("\n");
    printf("Usage: %s [OPTIONS] [FILE|DIRECTORY]...\n", DUPFIND_PROGNAME);
    printf("\n");
    printf("Options:\n");
    printf("  -r            Recursive directory traversal\n");
    printf("  -s            Size-only comparison (no hashing)\n");
    printf("  -q            Quiet mode (only exit code)\n");
    printf("  -h, --help    Display this help and exit\n");
    printf("  -V, --version Display version and exit\n");
    printf("\n");
    printf("If no arguments given, read file paths from stdin (one per line).\n");
    printf("\n");
    printf("Exit codes:\n");
    printf("  0  Success (duplicates found or not)\n");
    printf("  1  Runtime error (I/O failure, allocation failure)\n");
    printf("  2  Usage error (invalid flags, bad arguments)\n");
}

static void print_version(void)
{
    printf("%s %s\n", DUPFIND_PROGNAME, DUPFIND_VERSION);
}

int main(int argc, char *argv[])
{
    struct options opts = {0};  /* Zero-initialize all flags */
    struct file_list files = {0};
    struct dup_result result = {0};
    int opt;
    int exit_code = EXIT_SUCCESS_CODE;

    /* Parse command-line options */
    while ((opt = getopt_long(argc, argv, "rsqhV", long_options, NULL)) != -1) {
        switch (opt) {
        case 'r':
            opts.recursive = 1;
            break;
        case 's':
            opts.size_only = 1;
            break;
        case 'q':
            opts.quiet = 1;
            break;
        case 'h':
            print_usage();
            return EXIT_SUCCESS_CODE;
        case 'V':
            print_version();
            return EXIT_SUCCESS_CODE;
        default:
            /* getopt already printed error */
            fprintf(stderr, "Try '%s --help' for more information.\n", 
                    DUPFIND_PROGNAME);
            return EXIT_USAGE_ERROR;
        }
    }

    /* Initialize file list */
    if (file_list_init(&files) != 0) {
        err_msg("failed to allocate memory");
        return EXIT_RUNTIME_ERROR;
    }

    /* Acquire input paths */
    if (optind >= argc) {
        /* No arguments — read from stdin */
        if (read_paths_from_stdin(&files) != 0) {
            exit_code = EXIT_RUNTIME_ERROR;
            goto cleanup;
        }
    } else {
        /* Process command-line arguments */
        if (read_paths_from_args(argc - optind, argv + optind, &files) != 0) {
            exit_code = EXIT_RUNTIME_ERROR;
            goto cleanup;
        }
    }

    /* Scan all paths (expand directories if -r) */
    {
        struct file_list scanned = {0};
        size_t i;
        
        if (file_list_init(&scanned) != 0) {
            err_msg("failed to allocate memory");
            exit_code = EXIT_RUNTIME_ERROR;
            goto cleanup;
        }

        for (i = 0; i < files.count; i++) {
            if (scan_path(files.entries[i].path, &scanned, &opts) != 0) {
                /* scan_path already warned; continue with other paths */
            }
        }

        /* Replace input list with scanned results */
        file_list_free(&files);
        files = scanned;
    }

    /* Find duplicates */
    if (find_duplicates(&files, &result, &opts) != 0) {
        exit_code = EXIT_RUNTIME_ERROR;
        goto cleanup;
    }

    /* Output results */
    if (!opts.quiet) {
        print_duplicates(&result);
    }

cleanup:
    dup_result_free(&result);
    file_list_free(&files);
    return exit_code;
}
