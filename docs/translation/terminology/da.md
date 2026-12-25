# Terminology: Danish (da)

The Danish translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (number, definiteness, gender, compounds).

## Style rules

- Address the user with "du" (e.g. "Er du sikker på, at du vil afslutte nu?"), and only where a subject is needed.
- Use sentence case: English title case is not copied ("Close Window" - "Luk vindue"). Keep mnemonic underscores (`_Fil`) and format
  specifiers (`%s`, `%d`) as in the source.
- The ending is taken from the source: "…" (the character, without a space before it) and the colon stay.
- Buttons and menu items use the imperative: "Tilføj", "Gem", "Åbn". No accent on it: "Konverter", "Kopier".
- Progress messages use the present tense: "Indlæser…", "Gemmer…".
- Error messages "Failed to ..." are translated as "Kunne ikke ..." ("Kunne ikke gemme layoutet").
- "Toggle ..." is "Slå ... til/fra".
- "Add ... to ..." is "Føj ... til ..."; without a target it is "Tilføj ...".
- "(s)" of the source is not copied, the plural is used: "Open File(s)" - "Åbn filer".
- Compounds are written as one word ("afspilningsliste", "mediebibliotek"); a hyphen joins names and abbreviations
  ("DSP-indstillinger", "ID3v2-version"). With numbers: "16-bit lyd".
- A comma is put before subordinate clauses (the traditional "startkomma").
- Quotation marks are `"`, as in the source.
- Standard macOS menu items take the wording which is usual on macOS ("Skjul andre", "Anbring alle forrest").
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Dansk | Notes |
|---|---|---|
| playback | afspilning | |
| play | afspil | |
| pause | pause | state: "På pause" |
| stop | stop | state: "Stoppet" |
| previous | forrige | |
| next | næste | |
| shuffle | bland | noun: "blanding" |
| random | tilfældig | "Tilfældige numre" in the plural |
| repeat | gentagelse | the mode; "Gentag" is "Redo" |
| playback queue | afspilningskø | "Play Next" - "Afspil som næste", "Play Later" - "Afspil senere" |
| seek | spol | |
| seekbar | positionsbjælke | not "søgebjælke" |
| volume | lydstyrke | |
| volume bar | lydstyrkebjælke | |
| playing | der afspilles | "Playing Track" - "Nummer, der afspilles"; "Now playing" - "Afspilles nu" |
| current | aktuel | "Stop After Current Track" - "Stop efter aktuelt nummer" |
| player | afspiller | |
| equalizer | equalizer | |
| preamp | forforstærkning | |
| band | frekvensbånd | an EQ band; the metadata field (a music group) is "Band" |
| gain | forstærkning | |
| spectrum | spektrum | "Spectrum Analyzer" - "Spektrumanalysator"; its "Bar" is "søjle" |
| oscilloscope | oscilloskop | |
| visualization | visualisering | |

## Media and metadata

| English | Dansk | Notes |
|---|---|---|
| track | nummer | plural "numre"; not "spor", except in "spornummer" |
| album | album | plural "album" |
| artist | kunstner | |
| album artist | albumkunstner | |
| title | titel | |
| track number | spornummer | short: "Spornr."; "nummer" alone is a track |
| disc number | disknummer | |
| year | år | |
| date | dato | |
| genre | genre | plural "genrer" |
| composer | komponist | |
| comment | kommentar | |
| duration | varighed | |
| length | varighed | "længde" for the length of songs and buffers in the plugin settings |
| bitrate | bithastighed | |
| sample rate | samplingsfrekvens | |
| bit depth | bitdybde | "Bits per sample" - "Bit pr. sample" |
| channels | kanaler | |
| codec | codec | |
| album art | albumomslag | "Cover", "Artwork" - "Omslag" |
| tag | tag | plural "tags"; not "mærke" |
| metadata | metadata | |
| field | felt | |
| value | værdi | |
| properties | egenskaber | |
| ReplayGain | ReplayGain | not translated |
| scan | skan | noun: "skanning" |

## Playlist and files

| English | Dansk | Notes |
|---|---|---|
| playlist | afspilningsliste | |
| playlist tabs | faneblade med afspilningslister | |
| file | fil | |
| CUE sheet | CUE-sheet | not "stikordsliste" |
| folder | mappe | |
| location | placering | "Relocate" - "Flyt placering" |
| add | tilføj | "føj til" with a target |
| remove | fjern | out of a list |
| delete | slet | from disk: "Slet fra disk" |
| clear | ryd | |
| open | åbn | |
| load | indlæs | |
| save | gem | |
| rename | omdøb | |
| new | ny | agree: "Nyt felt" |
| edit | rediger | |
| copy | kopier | |
| cut | klip | |
| paste | indsæt | |
| crop | beskær | |
| select | vælg | |
| selection | markering | tracks in a playlist; "Selected track" - "Markeret nummer" |
| select all | vælg alle | |
| deselect all | fravælg alle | |
| invert selection | inverter markering | |
| sort | sorter | |
| group by | grupper efter | |
| ascending | stigende | |
| descending | faldende | |
| search | søg | |
| find | find | |
| import | importer | |
| export | eksporter | |
| media library | mediebibliotek | |
| supported formats | understøttede formater | |
| symlink | symbolsk link | |

## Settings and dialogs

| English | Dansk | Notes |
|---|---|---|
| preferences | indstillinger | the main window and menu item in GTKUI |
| settings | indstillinger | same as preferences; a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | konfigurer | |
| configuration | konfiguration | |
| default | standard | |
| reset to defaults | nulstil til standard | |
| preset | forhåndsindstilling | |
| plugin | udvidelsesmodul | "modul" in compounds: "afkodermodul" |
| output | uddata | "Output device" - "Uddataenhed" |
| input | inddata | |
| device | enhed | |
| enable | aktiver | |
| disable | deaktiver | |
| disabled | deaktiveret | "Enabled" - "Aktiveret" |
| on | til | |
| off | fra | |
| custom | tilpasset | |
| built-in | indbygget | |
| override | tilsidesæt | not "overskriv", which is "overwrite" |
| apply | anvend | |
| ok | OK | not "O.k." |
| cancel | afbryd | |
| close | luk | |
| quit | afslut | |
| help | hjælp | |
| about | om | |
| changelog | ændringslog | |
| license | licens | |
| translators | oversættere | |
| language | sprog | |
| appearance | udseende | |
| color | farve | |
| font | skrifttype | |
| size | størrelse | |
| bold | fed | |
| italic | kursiv | |
| alignment | justering | |
| left | venstre | alignment |
| right | højre | alignment |
| center | centreret | alignment |
| icon | ikon | |
| label | etiket | |
| name | navn | |
| type | type | |
| format | format | |
| hotkeys | genvejstaster | |
| key combination | tastekombination | |
| action | handling | |
| proxy | proxy | |
| server | server | |
| network | netværk | |
| username | brugernavn | |
| password | adgangskode | |
| port | port | |
| address | adresse | |
| command line | kommandolinje | |
| extension | filendelse | |
| thread | tråd | |
| pixels | pixels | |

## UI elements

| English | Dansk | Notes |
|---|---|---|
| window | vindue | |
| menu | menu | "context menu" - "genvejsmenu" |
| button | knap | |
| tab | faneblad | |
| column | kolonne | |
| status bar | statusbjælke | |
| title bar | titelbjælke | |
| system tray | statusfelt | |
| tray | statusfelt | |
| layout | layout | definite "layoutet", plural "layout" |
| design mode | designtilstand | |
| widget | element | |
| splitter | opdeler | |
| trash | papirkurv | also for "Recycle Bin", which has this name in Danish Windows |
| box | boks | "HBox" - "Vandret boks", "VBox" - "Lodret boks" |
| log | log | |
| drag and drop | træk og slip | |
| toolbar | værktøjslinje | |

## Conversion and processing

| English | Dansk | Notes |
|---|---|---|
| converter | konvertering | "Converter Error" - "Konverteringsfejl" |
| convert | konverter | |
| encoder | indkoder | |
| DSP | DSP | not translated |
| chain | kæde | |
| pipe | datakanal | |
| temporary file | midlertidig fil | |
| source | kilde | "kildefil" for a source file |
| clipping | klipning | |

## Common messages

| English | Dansk | Notes |
|---|---|---|
| error | fejl | |
| warning | advarsel | |
| info | info | |
| failed to ... | kunne ikke ... | |
| invalid value | ugyldig værdi | |
| nothing is selected | intet er valgt | |
| do you really want to ...? | er du sikker på, at du vil ...? | |
| loading... | indlæser... | |
| saving... | gemmer... | |
| scanning... | skanner... | |
| none | ingen | |
| all | alle | "All Music" - "Al musik" |
| single | enkelt | |
| multiple | flere | |
| untitled | unavngiven | |
| recommended | anbefalet | |
