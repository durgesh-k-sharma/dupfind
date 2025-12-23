/*
 * io.c — Input/output helpers
 *
 * Functions for reading paths from stdin and command-line,
 * and printing duplicate results.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compat.h"
#include "dupfind.h"

int read_paths_from_stdin(struct file_list *list)
{
    char *line = NULL;
    size_t len = 0;
    ssize_t nread;

    while ((nread = getline(&line, &len, stdin)) != -1) {
        char *path;
        size_t path_len;

        /* Strip trailing newline */
        while (nread > 0 && (line[nread - 1] == '\n' || line[nread - 1] == '\r')) {
            line[--nread] = '\0';
        }

        /* Skip empty lines */
        if (nread == 0) {
            continue;
        }

        /* Duplicate the path (file_list_add takes ownership) */
        path_len = (size_t)nread + 1;
        path = malloc(path_len);
        if (path == NULL) {
            err_msg("failed to allocate memory for path");
            free(line);
            return -1;
        }
        memcpy(path, line, path_len);

        /* Add to list with size 0 (will be filled by scan) */
        if (file_list_add(list, path, 0) != 0) {
            free(path);
            free(line);
            return -1;
        }
    }

    free(line);

    if (ferror(stdin)) {
        err_errno("error reading from stdin");
        return -1;
    }

    return 0;
}

int read_paths_from_args(int argc, char **argv, struct file_list *list)
{
    int i;

    for (i = 0; i < argc; i++) {
        char *path;
        size_t path_len;

        path_len = strlen(argv[i]) + 1;
        path = malloc(path_len);
        if (path == NULL) {
            err_msg("failed to allocate memory for path");
            return -1;
        }
        memcpy(path, argv[i], path_len);

        if (file_list_add(list, path, 0) != 0) {
            free(path);
            return -1;
        }
    }

    return 0;
}

void print_duplicates(const struct dup_result *result)
{
    size_t i, j;
    int first_group = 1;

    for (i = 0; i < result->count; i++) {
        const struct dup_group *group = &result->groups[i];

        /* Only print groups with 2+ files (actual duplicates) */
        if (group->count < 2) {
            continue;
        }

        /* Blank line between groups */
        if (!first_group) {
            printf("\n");
        }
        first_group = 0;

        for (j = 0; j < group->count; j++) {
            printf("%s\n", group->paths[j]);
        }
    }
}
