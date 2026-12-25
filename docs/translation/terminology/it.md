# Terminology: Italian (it)

The Italian translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (number, gender agreement).

## Style rules

- Address the user informally, with "tu" (e.g. "Vuoi davvero uscire?"), as the existing translation does.
- Use sentence case, like the English source ("Numero traccia", not "Numero Traccia"). Keep mnemonic underscores (`_File`) and format specifiers (`%s`, `%d`) as in the source.
- Take the trailing punctuation from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation; a trailing colon stays a colon.
- Buttons and menu items use the infinitive or imperative form of the verb: "Aggiungi", "Salva", "Apri".
- Status states use the participle or an adjective: "In pausa", "Fermato".
- Error messages "Failed to ..." are translated as "Impossibile ..." (e.g. "Impossibile salvare il layout"), not "Fallito il ...".
- Use "abilita / disabilita" for enable / disable.
- Use "cartella" for a folder, not "directory" or "folder".
- Use "rimuovi" when an item is only taken out of a list, and "elimina" when data is destroyed (from disk, tags).
- Use "seleziona" for choosing from a dialog or a list, and "selezione" for the selection of tracks in a playlist.
- Use "posizione" for a location (not "locazione" or "localizzazione"), and "avviso" for a warning (not "attenzione").
- Accents: use the correct grave accents ("modalità", "proprietà"), never "á".
- Terms that are commonly kept in English in Italian software stay English and invariable: "plugin" (not "plugins"), "playlist", "preset", "tag", "layout", "widget", "bitrate", "codec", "thread", "pipe", "proxy", "file".
- Do not translate product and format names: DeaDBeeF (always spelled this way), DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Italiano | Notes |
|---|---|---|
| playback | riproduzione | |
| play | riproduci | button / menu verb |
| pause | pausa | verb "Metti in pausa" where a verb is needed; state: "In pausa" |
| stop | ferma | state: "Fermato" |
| previous | precedente | feminine, agrees with "traccia" |
| next | successiva | feminine, agrees with "traccia"; not "prossima" |
| shuffle | mescola | mode name |
| random | casuale | mode name; "Tracce casuali" in the plural |
| repeat | ripeti | mode name |
| playback queue | coda di riproduzione | "Play Next" - "Riproduci dopo", "Play Later" - "Riproduci più tardi" |
| seek | ricerca | position jump |
| seekbar | barra di avanzamento | |
| volume | volume | |
| volume bar | barra del volume | |
| playing | in riproduzione | "Playing Track" - "Traccia in riproduzione"; not "in esecuzione" |
| current | corrente | "Stop After Current Track" - "Ferma dopo la traccia corrente"; not "attuale" |
| player | lettore | not "player" |
| equalizer | equalizzatore | |
| preamp | preamplificazione | |
| band | banda | an EQ band; "Zero Bands" - "Azzera bande" |
| gain | guadagno | |
| spectrum | spettro | |
| oscilloscope | oscilloscopio | |
| visualization | visualizzazione | |

## Media and metadata

| English | Italiano | Notes |
|---|---|---|
| track | traccia | feminine; plural "tracce"; not "brano" or "canzone" |
| album | album | invariable |
| artist | artista | |
| album artist | artista dell'album | |
| title | titolo | |
| track number | numero traccia | short form "N° traccia" in narrow columns |
| disc number | numero disco | |
| year | anno | |
| date | data | |
| genre | genere | |
| composer | compositore | |
| comment | commento | |
| duration | durata | |
| length | durata | same as duration |
| bitrate | bitrate | |
| sample rate | frequenza di campionamento | |
| bit depth | profondità di bit | |
| channels | canali | |
| codec | codec | |
| album art | copertina | "Cover art" - "Copertina"; not "Album Art" |
| tag | tag | invariable; not "etichetta" |
| metadata | metadati | not "metadata" |
| field | campo | |
| value | valore | |
| properties | proprietà | |
| ReplayGain | ReplayGain | not translated |
| scan | scansione | verb: "scansiona" |

## Playlist and files

| English | Italiano | Notes |
|---|---|---|
| playlist | playlist | invariable, feminine |
| playlist tabs | schede delle playlist | |
| file | file | invariable, masculine; plural "file" |
| CUE sheet | cuesheet | "cuesheet (CUE)" in longer texts |
| folder | cartella | plural "cartelle"; not "directory" |
| location | posizione | a URL is "URL"; not "locazione" |
| add | aggiungi | |
| remove | rimuovi | out of a list |
| delete | elimina | from disk; "Delete from Disk" - "Elimina dal disco" |
| clear | svuota | not "pulisci" |
| open | apri | |
| load | carica | |
| save | salva | |
| rename | rinomina | |
| new | nuovo | agree in gender: "Nuova playlist", "Nuova scheda" |
| edit | modifica | |
| copy | copia | |
| cut | taglia | |
| paste | incolla | |
| crop | mantieni solo selezione | |
| select | seleziona | choosing from a dialog or a list |
| selection | selezione | tracks in a playlist |
| select all | seleziona tutto | |
| deselect all | deseleziona tutto | |
| invert selection | inverti selezione | |
| sort | ordina | noun: "ordinamento" |
| group by | raggruppa per | |
| ascending | crescente | |
| descending | decrescente | |
| search | cerca | noun: "ricerca" |
| find | trova | menu item "_Cerca" is acceptable where "Search" is already used |
| import | importa | |
| export | esporta | |
| media library | libreria multimediale | |
| supported formats | formati supportati | |
| symlink | collegamento simbolico | |

## Settings and dialogs

| English | Italiano | Notes |
|---|---|---|
| preferences | preferenze | the main window and menu item in GTKUI |
| settings | impostazioni | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | configura | |
| configuration | configurazione | |
| default | predefinito | agree in gender and number |
| reset to defaults | ripristina predefiniti | |
| preset | preset | invariable; not "predefiniti" |
| plugin | plugin | invariable; not "plugins" |
| output | uscita | "Output plugin" - "Plugin di uscita" |
| input | ingresso | |
| device | dispositivo | |
| enable | abilita | |
| disable | disabilita | |
| disabled | disabilitato | agree in gender |
| on | attivo | short form in a list |
| off | non attivo | short form in a list |
| custom | personalizzato | agree in gender |
| built-in | integrato | |
| override | sostituisci | "Override bit depth" - "Sostituisci profondità di bit"; not "sovrascrivere" |
| apply | applica | |
| ok | OK | |
| cancel | annulla | |
| close | chiudi | |
| quit | esci | |
| help | aiuto | |
| about | informazioni | "About DeaDBeeF" - "Informazioni su DeaDBeeF" |
| changelog | registro delle modifiche | |
| license | licenza | |
| translators | traduttori | |
| language | lingua | |
| appearance | aspetto | |
| color | colore | |
| font | carattere | |
| size | dimensione | |
| bold | grassetto | |
| italic | corsivo | |
| alignment | allineamento | |
| left | sinistra | alignment |
| right | destra | alignment |
| center | centro | alignment |
| icon | icona | |
| label | etichetta | a button / widget label only; not for tags |
| name | nome | |
| type | tipo | |
| format | formato | |
| hotkeys | scorciatoie da tastiera | |
| key combination | combinazione di tasti | |
| action | azione | |
| proxy | proxy | |
| server | server | |
| network | rete | |
| username | nome utente | |
| password | password | |
| port | porta | |
| address | indirizzo | |
| command line | riga di comando | |
| extension | estensione | |
| thread | thread | |
| pixels | pixel | invariable |

## UI elements

| English | Italiano | Notes |
|---|---|---|
| window | finestra | |
| menu | menu | |
| button | pulsante | not "bottone" |
| tab | scheda | |
| column | colonna | |
| status bar | barra di stato | |
| title bar | barra del titolo | not "titlebar" |
| system tray | area di notifica | not "vassoio di sistema" |
| tray | area di notifica | |
| layout | layout | "UI layout" - "layout dell'interfaccia" |
| design mode | modalità progettazione | |
| widget | widget | |
| splitter | divisore | |
| box | contenitore | "HBox" - "Contenitore orizzontale", "VBox" - "Contenitore verticale" |
| log | registro | |
| drag and drop | trascinamento | |
| toolbar | barra degli strumenti | |

## Conversion and processing

| English | Italiano | Notes |
|---|---|---|
| converter | convertitore | |
| convert | converti | |
| encoder | codificatore | |
| DSP | DSP | not translated |
| chain | catena | |
| pipe | pipe | |
| temporary file | file temporaneo | |
| source | sorgente | "file sorgente" for a source file |
| clipping | clipping | |

## Common messages

| English | Italiano | Notes |
|---|---|---|
| error | errore | |
| warning | avviso | not "attenzione" |
| info | informazioni | |
| failed to ... | impossibile ... | |
| invalid value | valore non valido | |
| nothing is selected | nessun elemento selezionato | |
| do you really want to ...? | vuoi davvero ...? | |
| loading... | caricamento... | |
| saving... | salvataggio... | |
| scanning... | scansione... | |
| none | nessuno | |
| all | tutti | "Tutti i file" |
| single | singolo | "Single Value" - "Valore singolo" |
| multiple | multipli | "Edit Multiple Tracks" - "Modifica più tracce" |
| untitled | senza titolo | |
| recommended | consigliato | |
