/*
    MPRIS plugin for DeaDBeeF Player
    Copyright (C) Peter Lamby and other contributors
    See the file COPYING for more details
*/

#ifndef LYRICSFORMAT_H_
#define LYRICSFORMAT_H_

// In a file of its own for the unit tests, which are built without GLib.
// "unsynced lyrics" is the name in tracks which older versions have loaded from ID3v2 tags.
#define LYRICS_FORMAT "$if2($meta(lyrics),$meta(unsynced lyrics))"

#endif
