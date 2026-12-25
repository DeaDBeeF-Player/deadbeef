# Terminology: Polish (pl)

The Polish translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (case, number, gender agreement).

The older translations in `po/pl.po` are not consistent everywhere (for example "ścieżka" and "utwór" for a track, "katalog" and
"folder", "lista odtwarzania" and "playlista"). The terms below are for new translations and for corrections of old ones.

## Style rules

- Buttons and menu items use the imperative, second person singular: "Dodaj", "Zapisz", "Otwórz".
- Messages avoid addressing the user where possible; questions use "Czy na pewno chcesz ...?".
- Use sentence case, also where the English source has title case ("Stop After Current Track" - "Zatrzymaj po bieżącym utworze").
- Status states use the neuter participle: "Wstrzymane", "Zatrzymane", "Wyłączone".
- Error messages "Failed to ..." are translated as "Nie udało się ..." (not "Błąd zapisu ...").
- Take the ending from the source: the ellipsis is the character `…` where the source has it (not three dots), a trailing colon stays a colon.
- Keep mnemonic underscores (`_Plik`), format specifiers (`%s`, `%d`), `\n`, markup and leading/trailing whitespace as in the source.
- Quotation marks are `"`, as in the source.
- Standard macOS menu items (Services, Hide Others, Substitutions, ...) take the wording of macOS: "Usługi", "Ukryj pozostałe",
  "Zastąpienia".
- "Relocate" (change the path of the tracks of a playlist) is "Zmień lokalizację"; the source and destination paths are
  "Ścieżka źródłowa" and "Ścieżka docelowa".
- Vectorscope: "Persistence" - "Poświata", "Graticule" - "Siatka", "Trace color" - "Kolor linii".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Polski | Notes |
|---|---|---|
| playback | odtwarzanie | |
| play | odtwarzaj | "Odtwórz" for one thing: "Odtwórz losowy utwór" |
| pause | wstrzymaj | state: "Wstrzymane" |
| stop | zatrzymaj | state: "Zatrzymane" |
| previous | poprzedni | agrees with "utwór" |
| next | następny | agrees with "utwór" |
| shuffle | tasuj | mode name: "Tasowanie" |
| random | losowo | mode name; "Losowe utwory" in the plural |
| repeat | powtarzanie | mode name |
| playback queue | kolejka odtwarzania | "Play Next" - "Odtwórz po aktualnym utworze", "Play Later" - "Odtwórz później" |
| seek | przewijanie | |
| seekbar | pasek postępu | |
| volume | głośność | |
| volume bar | pasek głośności | |
| playing | odtwarzany | "Playing Track" - "Odtwarzany utwór" |
| current | bieżący | |
| player | odtwarzacz | |
| equalizer | korektor dźwięku | |
| preamp | preamp | |
| band | pasmo | an EQ band; the metadata field "Band" is "Zespół" |
| gain | wzmocnienie | |
| spectrum | widmo | "Spectrum Analyzer" - "Analizator widma"; its "Bar" is "słupek"; "pasek" is the seekbar, the volume bar and the status bar |
| oscilloscope | oscyloskop | |
| visualization | wizualizacja | |

## Media and metadata

| English | Polski | Notes |
|---|---|---|
| track | utwór | genitive "utworu", plural "utwory"; not "ścieżka", which is a path |
| album | album | |
| artist | wykonawca | not "artysta" |
| album artist | wykonawca albumu | |
| title | tytuł | |
| track number | numer utworu | |
| disc number | numer płyty | |
| year | rok | |
| date | data | |
| genre | gatunek | |
| composer | kompozytor | |
| comment | komentarz | |
| duration | długość | |
| length | długość | same as duration |
| bitrate | bitrate | |
| sample rate | częstotliwość próbkowania | |
| bit depth | rozdzielczość bitowa | |
| channels | kanały | |
| codec | kodek | |
| album art | okładka albumu | "Track Cover Art" - "Okładka utworu", "Artwork" - "Okładka" |
| tag | tag | not "etykieta" |
| metadata | metadane | |
| field | pole | |
| value | wartość | |
| properties | właściwości | |
| ReplayGain | ReplayGain | not translated |
| scan | skanowanie | verb: "skanuj" |

## Playlist and files

| English | Polski | Notes |
|---|---|---|
| playlist | playlista | not "lista odtwarzania" |
| playlist tabs | karty playlist | |
| file | plik | |
| CUE sheet | arkusz CUE | |
| folder | folder | not "katalog" |
| location | lokalizacja | |
| add | dodaj | |
| remove | usuń | |
| delete | usuń | "Delete from Disk" - "Usuń z dysku" |
| clear | wyczyść | |
| open | otwórz | |
| load | wczytaj | |
| save | zapisz | |
| rename | zmień nazwę | |
| new | nowy | agree in gender: "Nowa playlista", "Nowe pole" |
| edit | edytuj | the menu is "Edycja" |
| copy | kopiuj | |
| cut | wytnij | |
| paste | wklej | |
| crop | usuń pozostałe | |
| select | wybierz | choosing from a dialog or a list |
| selection | zaznaczenie | tracks in a playlist; "Selected Track" - "Zaznaczony utwór" |
| select all | zaznacz wszystko | |
| deselect all | odznacz wszystko | |
| invert selection | odwróć zaznaczenie | |
| sort | sortuj | noun: "sortowanie" |
| group by | grupuj według | |
| ascending | rosnąco | |
| descending | malejąco | |
| search | szukaj | |
| find | znajdź | |
| import | importuj | |
| export | eksportuj | |
| media library | biblioteka mediów | |
| supported formats | obsługiwane formaty | not "wspierane" |
| symlink | dowiązanie symboliczne | |

## Settings and dialogs

| English | Polski | Notes |
|---|---|---|
| preferences | preferencje | the main window and menu item in GTKUI; the preferences of a widget are "Ustawienia" |
| settings | ustawienia | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | konfiguruj | |
| configuration | konfiguracja | |
| default | domyślny | |
| reset to defaults | zresetuj do domyślnych | |
| preset | ustawienie | plural "ustawienia" |
| plugin | wtyczka | |
| output | wyjście | "Output plugin" - "Wtyczka wyjścia"; as an adjective "wyjściowy" |
| input | wejście | |
| device | urządzenie | |
| enable | włącz | |
| disable | wyłącz | |
| disabled | wyłączone | |
| on | włączone | |
| off | wyłączone | |
| custom | własny | agree in gender |
| built-in | wbudowany | |
| override | zastąp | "wymuś" for a value forced on the output or the UI ("Wymuś język") |
| apply | zastosuj | |
| ok | OK | |
| cancel | anuluj | |
| close | zamknij | |
| quit | zakończ | |
| help | pomoc | |
| about | o programie | |
| changelog | lista zmian | |
| license | licencja | |
| translators | tłumacze | |
| language | język | |
| appearance | wygląd | |
| color | kolor | |
| font | czcionka | |
| size | rozmiar | |
| bold | wytłuszczenie | |
| italic | kursywa | |
| alignment | wyrównanie | |
| left | lewo | alignment |
| right | prawo | alignment |
| center | środek | alignment |
| icon | ikona | |
| label | etykieta | a button / widget label only; not for tags |
| name | nazwa | |
| type | typ | |
| format | format | |
| hotkeys | skróty klawiszowe | |
| key combination | kombinacja klawiszy | |
| action | działanie | |
| proxy | proxy | |
| server | serwer | |
| network | sieć | |
| username | nazwa użytkownika | |
| password | hasło | |
| port | port | |
| address | adres | |
| command line | linia poleceń | a command of the user ("Shell Command") is "komenda" |
| extension | rozszerzenie | |
| thread | wątek | |
| pixels | piksele | |

## UI elements

| English | Polski | Notes |
|---|---|---|
| window | okno | |
| menu | menu | |
| button | przycisk | |
| tab | karta | |
| column | kolumna | |
| status bar | pasek stanu | |
| title bar | pasek tytułu | |
| system tray | obszar powiadamiania | |
| tray | obszar powiadamiania | |
| layout | układ | "UI layout" - "układ interfejsu" |
| design mode | tryb projektowania | |
| widget | widżet | |
| splitter | podziałka | its two parts are "sekcje" |
| box | kontener | |
| log | log | |
| drag and drop | przeciągnij i upuść | |
| toolbar | pasek narzędzi | |

## Conversion and processing

| English | Polski | Notes |
|---|---|---|
| converter | konwerter | |
| convert | konwertuj | |
| encoder | enkoder | |
| DSP | DSP | not translated |
| chain | łańcuch | |
| pipe | potok | |
| temporary file | plik tymczasowy | |
| source | źródło | "plik źródłowy" for a source file |
| clipping | przesterowanie | |

## Common messages

| English | Polski | Notes |
|---|---|---|
| error | błąd | |
| warning | ostrzeżenie | |
| info | informacje | |
| failed to ... | nie udało się ... | |
| invalid value | nieprawidłowa wartość | |
| nothing is selected | nic nie wybrano | "[Nic nie zaznaczono]" for tracks |
| do you really want to ...? | czy na pewno chcesz ...? | |
| loading... | ładowanie... | |
| saving... | zapisywanie... | |
| scanning... | skanowanie... | |
| none | brak | |
| all | wszystkie | "wszystko" without a noun |
| single | pojedynczy | |
| multiple | wiele | "Edit Multiple Tracks" - "Edytuj wiele utworów" |
| untitled | nienazwany | |
| recommended | zalecane | |
