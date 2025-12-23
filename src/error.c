/*
 * error.c — Centralized error reporting
 *
 * All errors go to stderr with program name prefix.
 * Messages are concise and actionable.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <errno.h>
#include "dupfind.h"

void err_msg(const char *fmt, ...)
{
    va_list ap;
    
    fprintf(stderr, "%s: ", DUPFIND_PROGNAME);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, "\n");
}

void err_errno(const char *fmt, ...)
{
    va_list ap;
    int saved_errno = errno;
    
    fprintf(stderr, "%s: ", DUPFIND_PROGNAME);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fprintf(stderr, ": %s\n", strerror(saved_errno));
}
