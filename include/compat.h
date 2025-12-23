/*
 * compat.h — Portability layer for cross-platform support
 *
 * Provides implementations of POSIX functions not available on Windows.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#ifndef COMPAT_H
#define COMPAT_H

#include <stddef.h>
#include <stdio.h>

/* ============================================================================
 * ssize_t definition for Windows (must come before getline)
 * ============================================================================ */

#ifdef _WIN32
#include <BaseTsd.h>
typedef SSIZE_T ssize_t;
#else
#include <sys/types.h>
#endif

/* ============================================================================
 * getline() implementation for non-POSIX systems
 * ============================================================================ */

#if defined(_WIN32) || !defined(_POSIX_C_SOURCE)

#include <stdlib.h>
#include <errno.h>

/**
 * Read a line from stream, dynamically allocating buffer as needed.
 * POSIX-compatible signature.
 */
static ssize_t dupfind_getline(char **lineptr, size_t *n, FILE *stream)
{
    char *buf;
    size_t capacity;
    size_t len = 0;
    int c;

    if (lineptr == NULL || n == NULL || stream == NULL) {
        errno = EINVAL;
        return -1;
    }

    buf = *lineptr;
    capacity = *n;

    if (buf == NULL || capacity == 0) {
        capacity = 128;
        buf = malloc(capacity);
        if (buf == NULL) {
            return -1;
        }
    }

    while ((c = fgetc(stream)) != EOF) {
        /* Grow buffer if needed */
        if (len + 2 > capacity) {
            size_t new_capacity = capacity * 2;
            char *new_buf = realloc(buf, new_capacity);
            if (new_buf == NULL) {
                *lineptr = buf;
                *n = capacity;
                return -1;
            }
            buf = new_buf;
            capacity = new_capacity;
        }

        buf[len++] = (char)c;

        if (c == '\n') {
            break;
        }
    }

    if (len == 0 && c == EOF) {
        *lineptr = buf;
        *n = capacity;
        return -1;
    }

    buf[len] = '\0';
    *lineptr = buf;
    *n = capacity;

    return (ssize_t)len;
}

#define getline dupfind_getline

#endif /* _WIN32 || !_POSIX_C_SOURCE */

#endif /* COMPAT_H */
