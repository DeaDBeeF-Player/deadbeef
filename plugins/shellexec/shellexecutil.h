#ifndef shellexecutil_h
#define shellexecutil_h

#include <deadbeef/deadbeef.h>
#include <limits.h>

// The size of the buffer for the command of a track
#ifdef __MINGW32__
// more than shellexec_system accepts, so that it can refuse a command which is too long
#    define SHELLEXEC_CMD_SIZE 32768
#else
#    define SHELLEXEC_CMD_SIZE _POSIX_ARG_MAX
#endif

#ifdef __cplusplus
extern "C" {
#endif

int
shellexec_eval_command (const char *shcommand, char *output, size_t size, DB_playItem_t *it);

// The command of a track for cmd.exe, with the fields quoted so that no tag or file name is read as a part of the command.
// Used by shellexec_eval_command on Windows; built on all platforms, for the tests.
int
shellexec_win_format_command (const char *shcommand, char *output, size_t size, DB_playItem_t *it);

// Runs a command (UTF-8) in the shell, like system()
int
shellexec_system (const char *command);

// Runs the command made by shellexec_eval_command, without waiting for it
int
shellexec_system_background (const char *command);

#ifdef __cplusplus
}
#endif

#endif /* shellexecutil_h */
