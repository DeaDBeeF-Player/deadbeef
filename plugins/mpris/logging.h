/*
    MPRIS plugin for DeaDBeeF Player
    Copyright (C) Peter Lamby and other contributors
    See the file COPYING for more details
*/

#ifndef LOGGING_H_
#define LOGGING_H_

// Shown only when "Enable logging" is on in the settings of this plugin
#define trace(...) { deadbeef->log_detailed (&plugin.plugin, 0, __VA_ARGS__); }

#endif
