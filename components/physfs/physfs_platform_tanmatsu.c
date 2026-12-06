// SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
// SPDX-License-Identifier: Zlib
//
// The parts of a PhysicsFS platform that physfs_platform_posix.c leaves out,
// for ESP-IDF. Stands in for physfs_platform_unix.c.

#define __PHYSICSFS_INTERNAL__
#include "physfs_platforms.h"
#include "physfs_internal.h"

#include <pthread.h>
#include <pwd.h>
#include <stdint.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

int __PHYSFS_platformInit(void)
{
    return 1;
}

void __PHYSFS_platformDeinit(void)
{
}

void __PHYSFS_platformDetectAvailableCDs(PHYSFS_StringCallback cb, void *data)
{
    (void)cb;
    (void)data;
}

// The directory part of argv[0], which the app sets to a path on the SD card.
char *__PHYSFS_platformCalcBaseDir(const char *argv0)
{
    const char *slash = argv0 ? strrchr(argv0, '/') : NULL;
    if (slash == NULL) {
        BAIL(PHYSFS_ERR_ARGV0_IS_NULL, NULL);
    }
    const size_t len = (size_t)(slash - argv0) + 1;
    char *retval = (char *)allocator.Malloc(len + 1);
    BAIL_IF(!retval, PHYSFS_ERR_OUT_OF_MEMORY, NULL);
    memcpy(retval, argv0, len);
    retval[len] = '\0';
    return retval;
}

// $HOME, else the user directory, with the app's name appended.
char *__PHYSFS_platformCalcPrefDir(const char *org, const char *app)
{
    (void)org;
    const char *base = __PHYSFS_getUserDir();
    BAIL_IF(!base, PHYSFS_ERR_OS_ERROR, NULL);
    const size_t len = strlen(base) + strlen(app) + 2;
    char *retval = (char *)allocator.Malloc(len);
    BAIL_IF(!retval, PHYSFS_ERR_OUT_OF_MEMORY, NULL);
    snprintf(retval, len, "%s%s/", base, app);
    return retval;
}

// physfs_platform_posix.c asks the user database when $HOME is not set.
// There is none.
struct passwd *getpwuid(uid_t uid)
{
    (void)uid;
    return NULL;
}

// ESP-IDF has no user IDs either.
__attribute__((weak)) uid_t getuid(void)
{
    return 0;
}

// FAT has no symbolic links, and ESP-IDF's VFS no lstat().
int lstat(const char *path, struct stat *buf)
{
    return stat(path, buf);
}

// ESP-IDF's pthread_self() asserts in a task that pthread_create() did not
// make, and the game runs on a plain FreeRTOS task. physfs_platform_posix.c
// only needs a thread ID for its recursive mutexes: give it the task handle
// (CMakeLists.txt renames its calls to this function).
pthread_t physfs_tanmatsu_thread_self(void)
{
    return (pthread_t)(uintptr_t)xTaskGetCurrentTaskHandle();
}
