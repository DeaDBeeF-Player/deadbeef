# Terminology: Norwegian Bokmål (nb)

The Norwegian Bokmål translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (number, definiteness, compounds).

## Style rules

- Address the user with "du" (e.g. "Vil du virkelig avslutte nå?"), and only where a subject is needed.
- Use sentence case: English title case is not copied ("Close Window" - "Lukk vindu"). Keep mnemonic underscores (`_Fil`) and format
  specifiers (`%s`, `%d`) as in the source.
- The ending is taken from the source: "…" (the character) and the colon stay. There is no space before "…" in menu items and buttons
  ("Åpne fil…"); the progress messages have one ("Laster …").
- Buttons and menu items use the imperative: "Legg til", "Lagre", "Åpne".
- Progress messages use the present tense: "Laster …", "Lagrer …".
- Error messages "Failed to ..." are translated as "Klarte ikke å ..." ("Klarte ikke å lagre layouten").
- Feminine nouns take the -a form in the definite singular: "fila", "mappa", "fana", "spillelista", "lista" (not "filen", "spillelisten").
- Compounds are written as one word ("spilleliste", "mediebibliotek"); a hyphen joins names and abbreviations ("DSP-oppsett", "ID3v2-versjon").
- Quotation marks are «...».
- Standard macOS menu items take Apple's wording ("Legg alle øverst", "Gå til fullskjermmodus").
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, HTTP.

## Player and playback

| English | Norsk bokmål | Notes |
|---|---|---|
| playback | avspilling | |
| play | spill | |
| pause | pause | state: "Pause" |
| stop | stopp | state: "Stoppet" |
| previous | forrige | |
| next | neste | |
| shuffle | bland | |
| random | tilfeldig | "Tilfeldige spor" in the plural |
| repeat | gjenta | |
| playback queue | avspillingskø | "Play Next" - "Spill etterpå", "Play Later" - "Spill senere" |
| seek | spol | |
| seekbar | søkebryter | |
| volume | volum | |
| volume bar | volumkontroll | |
| playing | spillende | "Playing Track" - "Spillende spor"; "Now playing" - "Spilles nå" |
| current | gjeldende | "Stop After Current Track" - "Stopp etter dette sporet" |
| player | spiller | |
| equalizer | equalizer | |
| preamp | forforsterkning | |
| band | bånd | an EQ band; the metadata field (a music group) is "Band" |
| gain | forsterkning | |
| spectrum | spektrum | "Spectrum Analyzer" - "Spektrumanalysator"; its "Bar" is "stolpe", not "takt" |
| oscilloscope | oscilloskop | |
| visualization | visualisering | |

## Media and metadata

| English | Norsk bokmål | Notes |
|---|---|---|
| track | spor | plural "spor" |
| album | album | |
| artist | artist | |
| album artist | albumartist | |
| title | tittel | |
| track number | spornummer | |
| disc number | disknummer | |
| year | år | |
| date | dato | |
| genre | sjanger | |
| composer | komponist | |
| comment | kommentar | |
| duration | lengde | also "Time:" where it shows the length of a track |
| length | lengde | same as duration |
| bitrate | bitrate | |
| sample rate | samplingsrate | |
| bit depth | bitdybde | also "bits per sample" |
| channels | kanaler | |
| codec | kodek | |
| album art | albumomslag | "Cover", "Artwork" - "Omslag"; "Track Cover Art" - "Sporomslag" |
| tag | metadata | |
| metadata | metadata | |
| field | felt | |
| value | verdi | |
| properties | egenskaper | |
| ReplayGain | ReplayGain | not translated |
| scan | analyser | ReplayGain; for the media library "søk" ("Søker …") |

## Playlist and files

| English | Norsk bokmål | Notes |
|---|---|---|
| playlist | spilleliste | definite "spillelista" |
| playlist tabs | spillelistefaner | |
| file | fil | definite "fila" |
| CUE sheet | CUE-sheet | |
| folder | mappe | definite "mappa" |
| location | adresse | also a URL; "Relocate" - "Endre plassering" |
| add | legg til | |
| remove | fjern | out of a list |
| delete | slett | from disk: "Slett fra disk" |
| clear | tøm | |
| open | åpne | |
| load | last inn | "les inn" for presets |
| save | lagre | |
| rename | endre navn på | |
| new | ny | agree: "Nytt felt" |
| edit | rediger | |
| copy | kopier | |
| cut | klipp ut | |
| paste | lim inn | |
| crop | beskjær | |
| select | velg | |
| selection | utvalg | tracks in a playlist; "markering" in Apple's text editing menu items |
| select all | velg alle | |
| deselect all | fravelg alle | |
| invert selection | inverter utvalg | |
| sort | sorter | |
| group by | gruppere etter | |
| ascending | stigende | |
| descending | synkende | |
| search | søk | |
| find | finn | |
| import | importer | |
| export | eksporter | |
| media library | mediebibliotek | |
| supported formats | støttede formater | |
| symlink | symlenke | |

## Settings and dialogs

| English | Norsk bokmål | Notes |
|---|---|---|
| preferences | innstillinger | the main window and menu item in GTKUI |
| settings | innstillinger | same as preferences; a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | sett opp | |
| configuration | oppsett | |
| default | standard | |
| reset to defaults | tilbakestill standardverdier | |
| preset | oppsett | |
| plugin | programtillegg | "tillegg" in compounds: "Grensesnittillegg" |
| output | utdata | "Output device" - "Utenhet" |
| input | inndata | |
| device | enhet | |
| enable | aktiver | also "slå på" |
| disable | deaktiver | also "slå av" |
| disabled | slått av | "Enabled" - "Aktivert" |
| on | på | |
| off | av | |
| custom | selvvalgt | not "egendefinert" or "tilpasset"; "Egne skallkommandoer" for shell commands |
| built-in | innebygd | |
| override | overstyr | |
| apply | bruk | |
| ok | OK | |
| cancel | avbryt | |
| close | lukk | |
| quit | avslutt | |
| help | hjelp | |
| about | om | |
| changelog | endringslogg | |
| license | lisens | |
| translators | oversettere | |
| language | språk | |
| appearance | utseende | |
| color | farge | |
| font | skrift | |
| size | størrelse | |
| bold | fet | |
| italic | kursiv | |
| alignment | justering | |
| left | venstre | alignment |
| right | høyre | alignment |
| center | sentrum | alignment; "Midten" in the list of the column dialog |
| icon | ikon | |
| label | tekst | |
| name | navn | |
| type | type | |
| format | format | |
| hotkeys | hurtigtaster | |
| key combination | tastekombinasjon | |
| action | handling | |
| proxy | mellomtjener | |
| server | tjener | |
| network | nettverk | |
| username | brukernavn | |
| password | passord | |
| port | port | |
| address | adresse | |
| command line | kommandolinje | |
| extension | filtype | "etternavn" in the converter |
| thread | tråd | |
| pixels | piksler | |

## UI elements

| English | Norsk bokmål | Notes |
|---|---|---|
| window | vindu | |
| menu | meny | |
| button | knapp | |
| tab | fane | definite "fana" |
| column | kolonne | |
| status bar | statuslinje | |
| title bar | tittellinje | |
| system tray | systemkurv | |
| tray | systemkurv | the trash is "søppelkurven", in the texts for macOS ("Trash") "papirkurven" |
| layout | layout | |
| design mode | designmodus | |
| widget | element | also "skjermelement" |
| splitter | splitter | |
| box | boks | "HBoks", "VBoks" |
| log | logg | |
| drag and drop | dra og slipp | |
| toolbar | verktøylinje | |

## Conversion and processing

| English | Norsk bokmål | Notes |
|---|---|---|
| converter | konvertering | "Converter Error" - "Konverteringsfeil" |
| convert | konverter | |
| encoder | omkoder | |
| DSP | DSP | not translated |
| chain | kjede | |
| pipe | rør | |
| temporary file | midlertidig fil | |
| source | kilde | "kildefil" for a source file |
| clipping | klipping | |

## Common messages

| English | Norsk bokmål | Notes |
|---|---|---|
| error | feil | |
| warning | advarsel | |
| info | info | |
| failed to ... | klarte ikke å ... | |
| invalid value | ugyldig verdi | |
| nothing is selected | ingenting er valgt | |
| do you really want to ...? | vil du virkelig ...? | |
| loading... | laster … | |
| saving... | lagrer … | |
| scanning... | søker … | |
| none | ingen | |
| all | alle | |
| single | enkelt | "Single Tracks" - "Enkeltspor" |
| multiple | flere | |
| untitled | navnløs | |
| recommended | anbefales | |
