# Terminology: Dutch (nl)

The Dutch translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (number, compounds).

## Style rules

- Address the user informally, with "je" (e.g. "Weet je zeker dat je wilt afsluiten?"), as the existing translation does.
- Use sentence case, also where the English source has title case ("Stop After Current Track" - "Stoppen na huidig nummer").
  Keep mnemonic underscores (`_Bestand`) and format specifiers (`%s`, `%d`) as in the source.
- Take the ending from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation;
  a trailing colon stays a colon.
- Quotation marks are ‘ ’.
- Standard macOS menu items (Services, Hide Others, Show Toolbar, Substitutions, Zoom, ...) take the wording of macOS, which
  uses the imperative: "Voorzieningen", "Verberg andere", "Toon knoppenbalk", "Vervanging", "Vergroot/verklein". An exception is
  "Quit DeaDBeeF" - "Sluit DeaDBeeF af": "Stop DeaDBeeF" would read as stopping the playback.
- "Relocate" (change the paths of the tracks of a playlist) is "Paden vervangen"; "Bronpad", "Doelpad".
- Vectorscope: "Persistence" - "Nalichten", "Graticule" - "Raster", "Trace color" - "Lijnkleur".
- Buttons and menu items use the infinitive: "Toevoegen", "Opslaan", "Openen".
- Status states use the participle: "Gepauzeerd", "Gestopt".
- Error messages "Failed to ..." are translated as "Kan ... niet ..." (e.g. "Kan indeling niet laden").
- Compounds are written as one word ("afspeellijst", "voorinstelling", "mediabibliotheek"-style compounds); join foreign words
  with a hyphen ("plug-in", "DSP-voorinstelling", "ID3v2-versie", "8-bit").
- Use "plug-in" (with hyphen, official Dutch spelling), not "plugin".
- Use "map" for a folder, not "directory" or "folder".
- Use "verwijderen" for both taking an item out of a list and destroying data; make the difference clear with the object
  ("Verwijderen uit afspeelwachtrij", "Verwijderen van schijf"). Use "wissen" only for clear (emptying).
- Use "kiezen" for choosing from a dialog or a list, and "selecteren"/"selectie" for the selection of tracks in a playlist.
- Use "nummer" for a track, not "track", "titel" or "liedje" ("titel" is only the Title field).
- Use "tag" for a metadata tag, not "etiket"; "label" stays "label".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Nederlands | Notes |
|---|---|---|
| playback | afspelen | not "weergave" |
| play | afspelen | |
| pause | pauzeren | state: "Gepauzeerd" |
| stop | stoppen | state: "Gestopt" |
| previous | vorige | |
| next | volgende | |
| shuffle | shuffle | mode name; "Shuffle - Nummers" |
| random | willekeurig | mode name; "Willekeurige nummers" in the plural |
| repeat | herhalen | |
| playback queue | afspeelwachtrij | "Play Next" - "Hierna afspelen", "Play Later" - "Later afspelen" |
| seek | spoelen | |
| seekbar | spoelbalk | not "zoekbalk" |
| volume | volume | |
| volume bar | volumebalk | |
| playing | afspelend | "Playing Track" - "Nu afspelend nummer"; not "spelend" |
| current | huidig | |
| player | speler | |
| equalizer | equalizer | |
| preamp | preamp | |
| band | band | an EQ band; "Zero Bands" - "Banden op nul" |
| gain | gain | |
| spectrum | spectrum | the "Bar" of the analyzer is "balk", its "Gap Size" is "Tussenruimte" |
| oscilloscope | oscilloscoop | |
| visualization | visualisatie | |

## Media and metadata

| English | Nederlands | Notes |
|---|---|---|
| track | nummer | plural "nummers"; not "track" |
| album | album | |
| artist | artiest | |
| album artist | albumartiest | |
| title | titel | |
| track number | volgnummer | |
| disc number | schijfnummer | |
| year | jaar | |
| date | datum | |
| genre | genre | |
| composer | componist | |
| comment | opmerking | |
| duration | duur | |
| length | duur | same as duration |
| bitrate | bitrate | |
| sample rate | samplesnelheid | |
| bit depth | bitdiepte | |
| channels | kanalen | |
| codec | codec | |
| album art | albumhoes | "Cover art" - "Hoes" |
| tag | tag | not "etiket" |
| metadata | metagegevens | |
| field | veld | |
| value | waarde | |
| properties | eigenschappen | |
| ReplayGain | ReplayGain | not translated |
| scan | scannen | noun: "scan" |

## Playlist and files

| English | Nederlands | Notes |
|---|---|---|
| playlist | afspeellijst | |
| playlist tabs | afspeellijsttabbladen | |
| file | bestand | plural "bestanden" |
| CUE sheet | CUE-sheet | not "informatietekst" |
| folder | map | plural "mappen" |
| location | locatie | a URL is "URL" |
| add | toevoegen | |
| remove | verwijderen | out of a list: "Verwijderen uit afspeelwachtrij" |
| delete | verwijderen | from disk: "Delete from Disk" - "Verwijderen van schijf" |
| clear | wissen | |
| open | openen | |
| load | laden | |
| save | opslaan | |
| rename | hernoemen | "Rename Playlist" - "Afspeellijst hernoemen" |
| new | nieuw | agree: "Nieuwe afspeellijst", "Nieuw veld" |
| edit | bewerken | |
| copy | kopiëren | |
| cut | knippen | |
| paste | plakken | |
| crop | bijsnijden | |
| select | kiezen | choosing from a dialog or a list |
| selection | selectie | tracks in a playlist |
| select all | alles selecteren | |
| deselect all | selectie ongedaan maken | |
| invert selection | selectie omkeren | |
| sort | sorteren | |
| group by | groeperen op | |
| ascending | oplopend | |
| descending | aflopend | |
| search | zoeken | |
| find | zoeken | |
| import | importeren | |
| export | exporteren | |
| media library | mediaverzameling | not "mediabibliotheek" |
| supported formats | ondersteunde formaten | |
| symlink | snelkoppeling | |

## Settings and dialogs

| English | Nederlands | Notes |
|---|---|---|
| preferences | voorkeuren | the main window and menu item in GTKUI |
| settings | instellingen | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | instellen | |
| configuration | configuratie | |
| default | standaard | "standaardwaarden" for default values |
| reset to defaults | standaardwaarden herstellen | |
| preset | voorinstelling | |
| plugin | plug-in | plural "plug-ins" |
| output | uitvoer | "Output plugin" - "Uitvoerplug-in" |
| input | invoer | |
| device | apparaat | |
| enable | inschakelen | |
| disable | uitschakelen | |
| disabled | uitgeschakeld | |
| on | aan | |
| off | uit | |
| custom | aangepast | |
| built-in | meegeleverd | |
| override | afdwingen | not "negeren"; "Overwrite" is "Overschrijven" |
| apply | toepassen | |
| ok | Oké | |
| cancel | annuleren | |
| close | sluiten | |
| quit | afsluiten | |
| help | help | not "hulp" |
| about | over | |
| changelog | wijzigingslog | |
| license | licentie | |
| translators | vertalers | |
| language | taal | |
| appearance | uiterlijk | |
| color | kleur | |
| font | lettertype | |
| size | grootte | |
| bold | vetgedrukt | |
| italic | cursief | |
| alignment | uitlijning | |
| left | links | alignment |
| right | rechts | alignment |
| center | gecentreerd | alignment |
| icon | pictogram | |
| label | label | |
| name | naam | |
| type | type | |
| format | formaat | "opmaak" for a format string ("titelopmaak") |
| hotkeys | sneltoetsen | |
| key combination | toetsencombinatie | |
| action | actie | |
| proxy | proxy | |
| server | server | |
| network | netwerk | |
| username | gebruikersnaam | |
| password | wachtwoord | |
| port | poort | |
| address | adres | |
| command line | opdrachtregel | |
| extension | extensie | |
| thread | thread | not "proces" |
| pixels | pixels | |

## UI elements

| English | Nederlands | Notes |
|---|---|---|
| window | venster | |
| menu | menu | |
| button | knop | |
| tab | tabblad | plural "tabbladen" |
| column | kolom | plural "kolommen" |
| status bar | statusbalk | |
| title bar | titelbalk | |
| system tray | systeemvak | |
| tray | systeemvak | |
| layout | indeling | "UI layout" - "interface-indeling" |
| design mode | ontwerpmodus | |
| widget | widget | |
| splitter | splitsing | |
| box | box | "HBox", "VBox" are not translated |
| log | logboek | |
| drag and drop | slepen en neerzetten | |
| toolbar | knoppenbalk | as in macOS: "Toon knoppenbalk" |

## Conversion and processing

| English | Nederlands | Notes |
|---|---|---|
| converter | converter | "Converter error" - "Converterfout" |
| convert | converteren | |
| encoder | codeerder | |
| DSP | DSP | not translated |
| chain | keten | not "ketting" |
| pipe | pipe | |
| temporary file | tijdelijk bestand | |
| source | bron | "bronbestand" for a source file |
| clipping | clipping | |

## Common messages

| English | Nederlands | Notes |
|---|---|---|
| error | fout | |
| warning | waarschuwing | |
| info | informatie | |
| failed to ... | kan ... niet ... | |
| invalid value | ongeldige waarde | |
| nothing is selected | er is niets geselecteerd | |
| do you really want to ...? | weet je zeker dat je ... wilt? | |
| loading... | bezig met laden… | |
| saving... | bezig met opslaan… | |
| scanning... | bezig met scannen… | |
| none | geen | |
| all | alle | "Alle bestanden" |
| single | enkel | "Single Value" - "Eén waarde" |
| multiple | meerdere | "Edit Multiple Tracks" - "Meerdere nummers bewerken" |
| untitled | naamloos | |
| recommended | aanbevolen | |
