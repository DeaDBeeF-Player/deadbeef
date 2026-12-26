/*
    shared/windows/mingw32_layer.h
    Copyright (C) 2016 Elio Blanca

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/
#ifndef _MINGW32_LAYER_H_
#define _MINGW32_LAYER_H_

#include <errno.h>
#include <dirent.h>
#include <malloc.h>
//#include <windows.h>
#include <stdio.h>
// The functions which are replaced below have to be declared before the macros with their names. Otherwise the macro
// renames the declaration in the header, which also names the symbol to link with (stat64): then it depends on the order
// of the libraries whether the calls reach our function or the one of the C runtime, which doesn't take UTF-8 paths.
#include <io.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <utime.h>
// The PATH_MAX of mingw is the limit of Windows, 260, in UTF-16 units. Our paths are UTF-8, where each unit can need
// 3 bytes: a buffer with PATH_MAX bytes has to have space for the longest path. This is the value of macOS.
#include <limits.h>
#undef PATH_MAX
#define PATH_MAX 1024
// min and max are defined in windows.h, but source files define them too
// undefine them to avoid redefinition warnings
#undef max
#undef min

// make mkdir and rmdir compatible with windows
#define mkdir(X,Y) win_mkdir(X, Y)
#define rmdir(X)   win_rmdir(X)

// Most of these values come from Elio's port, these values should be checked if they are still needed

#undef  EWOULDBLOCK
#define EWOULDBLOCK   EAGAIN
#define SHUT_WR       1
#define lstat         stat

#define PROT_READ     0x1
#define PROT_WRITE    0x2
/* This flag is only available in WinXP+ */
#ifdef FILE_MAP_EXECUTE
#define PROT_EXEC     0x4
#else
#define PROT_EXEC        0x0
#define FILE_MAP_EXECUTE 0
#endif

#define MAP_SHARED    0x01
#define MAP_PRIVATE   0x02
#define MAP_ANONYMOUS 0x20
#define MAP_ANON      MAP_ANONYMOUS
#define MAP_FAILED    ((void *) -1)

////

// used by plugin shellexec / check if needed
#ifndef _POSIX_ARG_MAX
#define _POSIX_ARG_MAX 255
#endif

// todo check
#ifndef NAME_MAX
#define NAME_MAX FILENAME_MAX
#endif

// used by plugin artwork / defined in libwin
#ifndef fnmatch
#include <fnmatch.h>
#endif

// used by shn
/*
 * File type macros which sys/stat.h doesn't have.  Sockets and links cannot be
 * distinguished on Windows and the macros S_ISSOCK and S_ISLNK are only defined
 * for compatibility.  These macros should always return false on Windows.
 */
#ifndef S_IFSOCK /* Socket */
#define S_IFSOCK 0
#endif
#define S_ISSOCK(mode) (((mode) & S_IFMT) == S_IFSOCK)

// ?
#include <pthread.h>
typedef pthread_t       db_thread_t;
typedef pthread_mutex_t *db_mutex_t;
typedef pthread_cond_t  *db_cond_t;

// ?
#define S_ISLNK(X) 0
/*
  _In_opt_   LPCTSTR lpBackupFileName,
  _In_       DWORD   dwReplaceFlags,
  _Reserved_ LPVOID  lpExclude,
  _Reserved_ LPVOID  lpReserved
);*/

#ifndef posix_memalign
#define posix_memalign(X, Y, Z) ({*X = __mingw_aligned_malloc (Z, Y); (*X) ? 0 : 1;})
#endif


// Included implementations:

// rename replacement which works with UTF-8 strings and when using as atomic write
#undef rename
#define rename(X,Y) rename_windows(X,Y)
int rename_windows(const char *, const char *);
// the Win32 error code (GetLastError) of the last failed rename in this thread
unsigned rename_windows_last_error(void);

int win_mkdir (const char *path, mode_t mode);
int win_rmdir (const char *path);

// Own scandir implementation
int scandir (const char *__dir, struct dirent ***__namelist, int (*__selector) (const struct dirent *), int (*__cmp) (const struct dirent **, const struct dirent **));

// The functions of the C runtime with UTF-8 paths

#ifdef __cplusplus
extern "C" {
#endif

// struct stat depends on this macro: it has to be the same for the callers and for stat.c
#if !defined(_FILE_OFFSET_BITS) || _FILE_OFFSET_BITS != 64
#error "The compatibility layer needs _FILE_OFFSET_BITS=64"
#endif
#define stat(X,Y) stat_windows(X,Y)
int stat_windows (const char *path, struct stat *buffer);

#define utime(X,Y) win_utime(X,Y)
int win_utime (const char *path, struct utimbuf *times);

#define unlink(X) win_unlink(X)
int win_unlink (const char *path);

#define opendir(X) win_opendir(X)
#define readdir(X) win_readdir(X)
#define closedir(X) win_closedir(X)
DIR *win_opendir (const char *path);
struct dirent *win_readdir (DIR *dir);
int win_closedir (DIR *dir);

#define mkstemp(X) win_mkstemp(X)
int win_mkstemp (char *template_name);

#define dlopen(X,Y) win_dlopen(X,Y)
void *win_dlopen (const char *path, int mode);

#ifdef __cplusplus
}
#endif

// mmap.c
void *mmap(void *, size_t, int, int, int, off_t);
int munmap(void *, size_t);

// these functions are not implemented in mingw (yet)
// strndup.c
char *strndup(const char *, size_t);
// strcasestr.c
char *strcasestr(const char *, const char *);

////

// Utility functions: TODO DESCRIBE
// utils.c

// convert from UTF-8 and UTF-16 (WCHAR_T) and vice-versa
// works as junk_iconv() and has same argument strucutre
int win_charset_conv (const void *in, int inlen, void *out, int outlen, const char *cs_in, const char *cs_out);

// convert path to DOS path (8.3 naming, ASCII)
int path_short(const char * path_in, char * path_out, int len);

// realpath implementation
char *realpath (const char *path, char *resolved_path);

#endif
