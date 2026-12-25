/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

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

// Running a command line program which gets data through its standard input or a temporary file:
// posix/platformprocess.c and windows/platformprocess.c. All strings are UTF-8.

#ifndef platformprocess_h
#define platformprocess_h

#include <stddef.h>
#include "platformfile.h"

#ifdef _WIN32
// Two paths, and the options of the program
#define PLATFORM_CMDLINE_MAX (2000 + PLATFORM_PATH_MAX * 2)
#else
#define PLATFORM_CMDLINE_MAX 2000
#endif

typedef struct platform_process_s platform_process_t;

// Returns NULL when the program can't be started. A shell, which exists only on POSIX, reports a missing program with
// the exit code instead.
platform_process_t *
platform_process_start (const char *cmdline);

// The file descriptor of the standard input (binary), closed by platform_process_finish.
int
platform_process_stdin (platform_process_t *process);

// Ends the input, waits for the end of the program, and returns its exit code.
int
platform_process_finish (platform_process_t *process);

// Prepares a path to be put between quotes in a command line. Returns -1 if it doesn't fit, and on Windows also when it
// has characters which can't be in the name of a file and are unsafe in a command line: quotes and control characters.
int
platform_escape_path_arg (const char *path, char *out, size_t size);

// The path with the separators which command line programs expect. Returns the path itself, the buffer with the result, or
// NULL if it doesn't fit.
const char *
platform_native_path (const char *path, char *buffer, size_t size);

// Creates a file in the temporary folder, and opens it for writing. The path receives its name. Returns the file
// descriptor, or -1.
int
platform_open_temp (const char *prefix, const char *suffix, char *path, size_t size);

#endif /* platformprocess_h */
