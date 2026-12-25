# Terminology: Swedish (sv)

The Swedish translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (gender, number, definite form).

## Style rules

- Address the user with "du" (e.g. "Vill du verkligen avsluta nu?").
- Use sentence case, also where the English source has title case ("Stop After Current Track" - "Stoppa efter aktuellt spår").
  Keep mnemonic underscores (`_Arkiv`) and format specifiers (`%s`, `%d`) as in the source.
- Take the ending from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation;
  a trailing colon stays a colon.
- Quotation marks are `"`, as in the source.
- Buttons and menu items use the imperative: "Lägg till", "Spara", "Öppna".
- Status states use the participle: "Pausad", "Stoppad".
- Progress messages use the present tense: "Läser in…", "Sparar…".
- Error messages "Failed to ..." are translated as "Det gick inte att ..." ("Det gick inte att spara spellistan"). Older texts
  also have "Misslyckades med att ...".
- Standard macOS menu items (Services, Hide Others, Show Toolbar, Substitutions, Zoom, ...) take the wording of macOS:
  "Tjänster", "Göm övriga", "Visa verktygsfältet", "Ersättningar", "Zooma".
- Compounds are written as one word ("spellista", "mediebibliotek"); names and abbreviations are joined with a hyphen
  ("DSP-förinställning", "GUI-insticksmodul").
- "Relocate" (change the paths of the tracks of a playlist) is "Ersätt sökvägar"; "Källsökväg", "Målsökväg".
- Vectorscope: "Persistence" - "Efterglöd", "Graticule" - "Rutnät", "Trace color" - "Linjefärg".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Svenska | Notes |
|---|---|---|
| playback | uppspelning | |
| play | spela | |
| pause | pausa | button "Paus"; state "Pausad" |
| stop | stoppa | button "Stopp"; state "Stoppad" |
| previous | föregående | |
| next | nästa | |
| shuffle | blanda | mode name |
| random | slumpmässig | "Slumpmässiga spår" in the plural |
| repeat | upprepa | |
| playback queue | uppspelningskö | "Play Next" - "Spela nästa", "Play Later" - "Spela senare" |
| seek | sök | "Sök 5s framåt" |
| seekbar | sökfält | |
| volume | volym | |
| volume bar | volymfält | |
| playing | som spelas | "Currently playing track" - "Spår som spelas just nu"; "Now playing" - "Spelas nu" |
| current | aktuell | "aktuellt spår", "aktuell spellista" |
| player | spelare | |
| equalizer | frekvenskorrigerare | |
| preamp | förförstärkare | |
| band | band | |
| gain | förstärkning | not "vinst" |
| spectrum | spektrum | the "Bar" of the analyzer is "stapel", not "takt" |
| oscilloscope | oscilloskop | |
| visualization | visualisering | |

## Media and metadata

| English | Svenska | Notes |
|---|---|---|
| track | spår | plural "spår" |
| album | album | plural "album" |
| artist | artist | |
| album artist | albumartist | |
| title | titel | |
| track number | spårnummer | |
| disc number | skivnummer | |
| year | år | |
| date | datum | |
| genre | genre | |
| composer | kompositör | |
| comment | kommentar | |
| duration | längd | |
| length | längd | same as duration |
| bitrate | bithastighet | |
| sample rate | samplingshastighet | |
| bit depth | bitdjup | |
| channels | kanaler | |
| codec | codec | |
| album art | albumillustration | the widget; "Track Cover Art" - "Spårets omslagsbild"; "omslag" for artwork in general |
| tag | tagg | not "etikett" |
| metadata | metadata | |
| field | fält | |
| value | värde | |
| properties | egenskaper | |
| ReplayGain | ReplayGain | not translated |
| scan | skanna | noun: "skanning" |

## Playlist and files

| English | Svenska | Notes |
|---|---|---|
| playlist | spellista | plural "spellistor" |
| playlist tabs | spellisteflikar | |
| file | fil | the "File" menu is "Arkiv" |
| CUE sheet | CUE-fil | not "körschema" |
| folder | mapp | plural "mappar" |
| location | plats | |
| add | lägg till | |
| remove | ta bort | |
| delete | ta bort | from disk: "Ta bort från disk" |
| clear | rensa | |
| open | öppna | |
| load | läs in | |
| save | spara | |
| rename | byt namn på | |
| new | ny | agree: "Ny spellista", "Nytt fält" |
| edit | redigera | |
| copy | kopiera | |
| cut | klipp ut | |
| paste | klistra in | |
| crop | beskär | |
| select | välj | choosing from a dialog or a list; tracks are "markerade" |
| selection | markering | tracks in a playlist |
| select all | välj alla | |
| deselect all | välj inga | |
| invert selection | invertera val | |
| sort | sortera | |
| group by | gruppera efter | |
| ascending | stigande | |
| descending | fallande | |
| search | sök | |
| find | hitta | "Find Next" - "Sök nästa", as in macOS |
| import | importera | |
| export | exportera | |
| media library | mediebibliotek | |
| supported formats | format som stöds | |
| symlink | symlink | |

## Settings and dialogs

| English | Svenska | Notes |
|---|---|---|
| preferences | inställningar | the main window and menu item in GTKUI; not "egenskaper", which is "properties" |
| settings | inställningar | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | konfigurera | |
| configuration | konfiguration | |
| default | standard | "standardvärde" for a default value |
| reset to defaults | återställ till standardinställningar | |
| preset | förinställning | |
| plugin | insticksmodul | plural "insticksmoduler" |
| output | utmatning | "Output device" - "Utmatningsenhet" |
| input | inmatning | |
| device | enhet | |
| enable | aktivera | |
| disable | inaktivera | |
| disabled | avaktiverat | |
| on | på | |
| off | av | |
| custom | anpassad | agree: "Anpassat", "Anpassade" |
| built-in | inbyggd | |
| override | åsidosätt | |
| apply | verkställ | a layout: "Tillämpa layout" |
| ok | OK | |
| cancel | avbryt | |
| close | stäng | |
| quit | avsluta | |
| help | hjälp | |
| about | om | |
| changelog | ändringslogg | |
| license | licens | |
| translators | översättare | |
| language | språk | |
| appearance | utseende | |
| color | färg | |
| font | typsnitt | |
| size | storlek | |
| bold | fet | |
| italic | kursiv | |
| alignment | justering | |
| left | vänster | alignment |
| right | höger | alignment |
| center | mitten | alignment |
| icon | ikon | |
| label | etikett | |
| name | namn | |
| type | typ | |
| format | format | |
| hotkeys | snabbtangenter | |
| key combination | tangentkombination | |
| action | åtgärd | |
| proxy | proxy | |
| server | server | |
| network | nätverk | |
| username | användarnamn | |
| password | lösenord | |
| port | port | |
| address | adress | |
| command line | kommandorad | |
| extension | filändelse | not "filtillägg" |
| thread | tråd | |
| pixels | pixlar | |

## UI elements

| English | Svenska | Notes |
|---|---|---|
| window | fönster | |
| menu | meny | |
| button | knapp | |
| tab | flik | plural "flikar" |
| column | kolumn | |
| status bar | statusfält | |
| title bar | titelrad | |
| system tray | systemfält | |
| tray | systemfält | |
| layout | layout | "UI layout" - "gränssnittslayout" |
| design mode | designläge | |
| widget | widget | |
| splitter | avskiljare | also for "divider" |
| box | låda | "HBox", "VBox" are not translated |
| log | logg | |
| drag and drop | dra och släpp | |
| toolbar | verktygsfält | |

## Conversion and processing

| English | Svenska | Notes |
|---|---|---|
| converter | konverterare | |
| convert | konvertera | |
| encoder | kodare | |
| DSP | DSP | not translated |
| chain | kedja | |
| pipe | pipe | |
| temporary file | temporär fil | |
| source | källa | "källfil" for a source file |
| clipping | klippning | |

## Common messages

| English | Svenska | Notes |
|---|---|---|
| error | fel | |
| warning | varning | |
| info | info | |
| failed to ... | det gick inte att ... | |
| invalid value | ogiltigt värde | |
| nothing is selected | inget är valt | |
| do you really want to ...? | vill du verkligen ...? | |
| loading... | läser in… | |
| saving... | sparar… | |
| scanning... | skannar… | |
| none | ingen | |
| all | alla | |
| single | enstaka | |
| multiple | flera | |
| untitled | namnlös | |
| recommended | rekommenderad | |
