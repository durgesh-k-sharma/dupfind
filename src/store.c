/*
 * store.c — Data structure management
 *
 * Dynamic arrays for file entries and duplicate grouping.
 * All memory ownership is explicit and documented.
 *
 * SPDX-License-Identifier: MIT
 * Copyright (c) 2025
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dupfind.h"

/* ============================================================================
 * File List Management
 * ============================================================================ */

int file_list_init(struct file_list *list)
{
    list->entries = malloc(INITIAL_PATH_CAPACITY * sizeof(struct file_entry));
    if (list->entries == NULL) {
        return -1;
    }
    list->count = 0;
    list->capacity = INITIAL_PATH_CAPACITY;
    return 0;
}

int file_list_add(struct file_list *list, char *path, uint64_t size)
{
    /* Grow array if needed */
    if (list->count >= list->capacity) {
        size_t new_capacity = list->capacity * 2;
        struct file_entry *new_entries;
        
        new_entries = realloc(list->entries, new_capacity * sizeof(struct file_entry));
        if (new_entries == NULL) {
            err_msg("failed to grow file list");
            return -1;
        }
        list->entries = new_entries;
        list->capacity = new_capacity;
    }

    /* Add entry (takes ownership of path) */
    list->entries[list->count].path = path;
    list->entries[list->count].size = size;
    list->entries[list->count].hash[0] = '\0';
    list->entries[list->count].hash_computed = 0;
    list->count++;

    return 0;
}

void file_list_free(struct file_list *list)
{
    size_t i;
    
    if (list->entries != NULL) {
        for (i = 0; i < list->count; i++) {
            free(list->entries[i].path);
        }
        free(list->entries);
    }
    list->entries = NULL;
    list->count = 0;
    list->capacity = 0;
}

/* ============================================================================
 * Duplicate Result Management
 * ============================================================================ */

static int dup_result_init(struct dup_result *result)
{
    result->groups = malloc(INITIAL_GROUP_CAPACITY * sizeof(struct dup_group));
    if (result->groups == NULL) {
        return -1;
    }
    result->count = 0;
    result->capacity = INITIAL_GROUP_CAPACITY;
    return 0;
}

static int dup_group_init(struct dup_group *group)
{
    group->paths = malloc(INITIAL_PATH_CAPACITY * sizeof(char *));
    if (group->paths == NULL) {
        return -1;
    }
    group->count = 0;
    group->capacity = INITIAL_PATH_CAPACITY;
    return 0;
}

static int dup_group_add(struct dup_group *group, char *path)
{
    if (group->count >= group->capacity) {
        size_t new_capacity = group->capacity * 2;
        char **new_paths;
        
        new_paths = realloc(group->paths, new_capacity * sizeof(char *));
        if (new_paths == NULL) {
            return -1;
        }
        group->paths = new_paths;
        group->capacity = new_capacity;
    }

    group->paths[group->count++] = path;  /* Borrow, don't copy */
    return 0;
}

static int dup_result_add_group(struct dup_result *result, struct dup_group *group)
{
    if (result->count >= result->capacity) {
        size_t new_capacity = result->capacity * 2;
        struct dup_group *new_groups;
        
        new_groups = realloc(result->groups, new_capacity * sizeof(struct dup_group));
        if (new_groups == NULL) {
            return -1;
        }
        result->groups = new_groups;
        result->capacity = new_capacity;
    }

    result->groups[result->count++] = *group;
    return 0;
}

void dup_result_free(struct dup_result *result)
{
    size_t i;
    
    if (result->groups != NULL) {
        for (i = 0; i < result->count; i++) {
            free(result->groups[i].paths);  /* Free path array, not paths themselves */
        }
        free(result->groups);
    }
    result->groups = NULL;
    result->count = 0;
    result->capacity = 0;
}

/* ============================================================================
 * Duplicate Detection
 * ============================================================================ */

/* Comparison function for qsort by size */
static int compare_by_size(const void *a, const void *b)
{
    const struct file_entry *ea = (const struct file_entry *)a;
    const struct file_entry *eb = (const struct file_entry *)b;
    
    if (ea->size < eb->size) return -1;
    if (ea->size > eb->size) return 1;
    return 0;
}

/* Comparison function for qsort by hash */
static int compare_by_hash(const void *a, const void *b)
{
    const struct file_entry *ea = (const struct file_entry *)a;
    const struct file_entry *eb = (const struct file_entry *)b;
    
    return strcmp(ea->hash, eb->hash);
}

int find_duplicates(struct file_list *list, struct dup_result *result,
                    const struct options *opts)
{
    size_t i, group_start;

    if (dup_result_init(result) != 0) {
        err_msg("failed to allocate duplicate result");
        return -1;
    }

    if (list->count < 2) {
        /* No duplicates possible */
        return 0;
    }

    /* Sort by size first */
    qsort(list->entries, list->count, sizeof(struct file_entry), compare_by_size);

    /* Process size groups */
    group_start = 0;
    for (i = 1; i <= list->count; i++) {
        /* Check if we've reached end of a size group */
        if (i == list->count || list->entries[i].size != list->entries[group_start].size) {
            size_t group_size = i - group_start;
            
            if (group_size >= 2) {
                /* Multiple files with same size — potential duplicates */
                
                if (!opts->size_only) {
                    /* Compute hashes for this size group */
                    size_t j;
                    for (j = group_start; j < i; j++) {
                        if (!list->entries[j].hash_computed) {
                            if (hash_file(list->entries[j].path, 
                                         list->entries[j].hash) == 0) {
                                list->entries[j].hash_computed = 1;
                            } else {
                                /* Hash failed — use empty hash (won't match anything) */
                                list->entries[j].hash[0] = '\0';
                                list->entries[j].hash_computed = 1;
                            }
                        }
                    }
                    
                    /* Sort this size group by hash */
                    qsort(list->entries + group_start, group_size, 
                          sizeof(struct file_entry), compare_by_hash);
                    
                    /* Find hash subgroups */
                    size_t hash_start = group_start;
                    for (j = group_start + 1; j <= i; j++) {
                        if (j == i || 
                            strcmp(list->entries[j].hash, 
                                   list->entries[hash_start].hash) != 0) {
                            size_t hash_group_size = j - hash_start;
                            
                            if (hash_group_size >= 2 && 
                                list->entries[hash_start].hash[0] != '\0') {
                                /* Found duplicates */
                                struct dup_group group;
                                size_t k;
                                
                                if (dup_group_init(&group) != 0) {
                                    err_msg("failed to allocate duplicate group");
                                    return -1;
                                }
                                
                                for (k = hash_start; k < j; k++) {
                                    if (dup_group_add(&group, list->entries[k].path) != 0) {
                                        free(group.paths);
                                        err_msg("failed to add to duplicate group");
                                        return -1;
                                    }
                                }
                                
                                if (dup_result_add_group(result, &group) != 0) {
                                    free(group.paths);
                                    err_msg("failed to add duplicate group");
                                    return -1;
                                }
                            }
                            
                            hash_start = j;
                        }
                    }
                } else {
                    /* Size-only mode: all same-size files are "duplicates" */
                    struct dup_group group;
                    size_t j;
                    
                    if (dup_group_init(&group) != 0) {
                        err_msg("failed to allocate duplicate group");
                        return -1;
                    }
                    
                    for (j = group_start; j < i; j++) {
                        if (dup_group_add(&group, list->entries[j].path) != 0) {
                            free(group.paths);
                            err_msg("failed to add to duplicate group");
                            return -1;
                        }
                    }
                    
                    if (dup_result_add_group(result, &group) != 0) {
                        free(group.paths);
                        err_msg("failed to add duplicate group");
                        return -1;
                    }
                }
            }
            
            group_start = i;
        }
    }

    return 0;
}
