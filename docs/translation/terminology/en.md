# Terminology: English (source)

This is the primary list of UI terms that must be translated the same way everywhere in DeaDBeeF
(GTK UI, macOS UI, plugins, and the `po/` catalogs). Each language file in this folder (for example
[uk.md](uk.md)) has the same sections and the same terms in the same order. When a term is added, renamed or
removed here, update every language file.

How to use:

- Look up a term here first, then use the translation from the language file, in every form and context.
- If a source string uses a word from this list in a new way, keep the translation consistent and add a note.
- Keep one English term to one translation, and one translation to one English term, unless a note says otherwise.
- Product and format names (DeaDBeeF, DSP, ReplayGain, ID3v2, FLAC, URL, ...) are not translated.

## Wording of the English texts

This section is about the source texts only; the language files have style rules of their own instead of it.

- gtkui and CocoaUI share the texts and their translations: use the same English text for the same thing in both.
- Title case as in Apple's style ("Stop After Current Track", "Jump to Current Track"): menu items, buttons, titles of
  windows, tabs and columns. Articles, "and", "or", "as" and short prepositions are in lower case.
- Sentence case ("Proxy server address:", "16-bit signed int"): labels, check boxes, radio buttons, values of popups,
  and whole sentences.
- The ellipsis is the character "…", without a space before it, not three dots: "Select Folder…".
- After a change of an English text, use `scripts/po_tool.py rename` to keep its translations.

## Player and playback

| Term | Context / notes |
|---|---|
| playback | the act of playing audio; "Playback" menu, "Scroll Follows Playback" |
| play | verb on the Play button and menu item |
| pause | verb; the state is "Paused" |
| stop | verb; the state is "Stopped" |
| previous | previous track button |
| next | next track button |
| shuffle | playback order mode: random order without repeats |
| random | playback order mode: random pick each time |
| repeat | repeat mode: off / all tracks / one track |
| playback queue | list of tracks queued to play next ("Play Next", "Play Later") |
| seek | jump to a position within the track |
| seekbar | the position slider |
| volume | audio loudness |
| volume bar | the volume slider |
| playing | the track that is currently playing ("Playing Track") |
| current | the currently playing track ("Stop After Current Track") |
| player | the application / the Player section of preferences |
| equalizer | the EQ window |
| preamp | gain stage before the EQ bands |
| band | an EQ frequency band |
| gain | amplification in dB |
| spectrum | spectrum analyzer |
| oscilloscope | waveform visualization |
| visualization | spectrum, oscilloscope and other visual widgets |

## Media and metadata

| Term | Context / notes |
|---|---|
| track | a single audio item in a playlist; also a track of an album |
| album | |
| artist | |
| album artist | |
| title | the title of a track or other titled item |
| track number | |
| disc number | |
| year | |
| date | |
| genre | |
| composer | |
| comment | |
| duration | length of a track in time |
| length | same meaning as duration where the string uses "Length" |
| bitrate | |
| sample rate | |
| bit depth | |
| channels | |
| codec | |
| album art | the cover image of an album ("Album Art", "Cover art") |
| tag | metadata stored in a file (ID3v2, APEv2, ...) |
| metadata | track information |
| field | a single metadata field (name and value) |
| value | |
| properties | track / item properties dialog |
| ReplayGain | not translated; "scan" and "scan results" are translated |
| scan | analyze files (ReplayGain scan, media library scan) |

## Playlist and files

| Term | Context / notes |
|---|---|
| playlist | a list of tracks; also a tab in the UI |
| playlist tabs | |
| file | |
| CUE sheet | a .cue file, or the same data inside of an audio file ("Embedded Cuesheet") |
| folder | a directory in the file system |
| location | URL or path of a track |
| add | put items into a playlist or a list |
| remove | take an item out of a list, without deleting it from disk |
| delete | destroy data; "Delete from Disk" |
| clear | empty a playlist / the log |
| open | |
| load | read something from a file or the disk ("Load Playlist", "Load Preset") |
| save | |
| rename | |
| new | |
| edit | |
| copy | |
| cut | |
| paste | |
| crop | remove everything except the selection |
| select | choose an item from a dialog or a list ("Select Action", "Select Folder…") |
| selection | tracks selected in the playlist |
| select all | |
| deselect all | |
| invert selection | |
| sort | |
| group by | |
| ascending | |
| descending | |
| search | |
| find | |
| import | |
| export | |
| media library | the library plugin and its UI |
| supported formats | |
| symlink | symbolic link |

## Settings and dialogs

| Term | Context / notes |
|---|---|
| preferences | the main application settings window and menu item in GTKUI |
| settings | settings of a plugin or dialog; the main application settings window and menu item in CocoaUI |
| configure | open the configuration of a plugin or a widget |
| configuration | |
| default | the default value, or the thing used by default |
| reset to defaults | |
| preset | a saved set of parameters (EQ, DSP, encoder presets) |
| plugin | |
| output | audio output (plugin, device) and converter output |
| input | |
| device | |
| enable | |
| disable | |
| disabled | state |
| on | |
| off | |
| custom | user-defined, as opposed to built-in |
| built-in | |
| override | |
| apply | |
| ok | |
| cancel | |
| close | |
| quit | exit the application |
| help | |
| about | the About dialog and menu item |
| changelog | |
| license | |
| translators | |
| language | |
| appearance | |
| color | |
| font | |
| size | |
| bold | |
| italic | |
| alignment | |
| left | alignment |
| right | alignment |
| center | alignment |
| icon | |
| label | |
| name | the name of a thing (preset, field, file) |
| type | |
| format | a format string or an audio format |
| hotkeys | keyboard shortcuts |
| key combination | |
| action | a command that can be bound to a button or a hotkey |
| proxy | |
| server | |
| network | |
| username | |
| password | |
| port | |
| address | |
| command line | |
| extension | file extension |
| thread | |
| pixels | |

## UI elements

| Term | Context / notes |
|---|---|
| window | |
| menu | |
| button | |
| tab | |
| column | playlist column |
| status bar | |
| title bar | the window title bar |
| system tray | |
| tray | |
| layout | UI layout (saved arrangement of widgets) |
| design mode | mode that allows editing the layout |
| widget | a UI element placed in a layout |
| splitter | not "divider" |
| trash | the Trash on macOS and in the GTK UI; CocoaUI on Linux and Windows says "Recycle Bin" |
| box | a container: HBox, VBox |
| log | the log window |
| drag and drop | |
| toolbar | |

## Conversion and processing

| Term | Context / notes |
|---|---|
| converter | the Converter plugin |
| convert | |
| encoder | an external or built-in program that encodes audio |
| DSP | not translated |
| chain | the DSP plugin chain |
| pipe | encoder input method |
| temporary file | |
| source | the source file or format |
| clipping | |

## Common messages

| Term | Context / notes |
|---|---|
| error | |
| warning | |
| info | |
| failed to ... | prefix of an error message: "Failed to save the layout" |
| invalid value | |
| nothing is selected | |
| do you really want to ...? | confirmation prompt |
| loading... | |
| saving... | |
| scanning... | |
| none | |
| all | |
| single | |
| multiple | |
| untitled | |
| recommended | |
