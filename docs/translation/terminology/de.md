# Terminology: German (de)

The German translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (case, number, gender agreement).

## Style rules

- Full sentences and messages address the user formally with "Sie" ("Möchten Sie wirklich beenden?"), but short
  prompts and labels may use the neutral infinitive ("Ohne Speichern fortfahren?", "Datei auswählen").
- Buttons, menu items and actions use the infinitive: "Hinzufügen", "Speichern", "Öffnen", "Nach unten verschieben".
  Do not mix in imperatives ("Springe ...", "Schreibe ...").
- Status states use the participle: "Pausiert", "Angehalten".
- Progress messages use the passive form "Wird ... …": "Wird geladen…", "Wird gespeichert…",
  "Wird gescannt…". Do not use the bare first-person form ("Lade…") or "Lädt…".
- Error messages "Failed to ..." are translated as "Fehler beim ..." ("Fehler beim Speichern des Layouts").
- Keep mnemonic underscores (`_Datei`), format specifiers (`%s`, `%d`), `\n`, markup and leading/trailing whitespace
  as in the source. Take the ending from the source: the ellipsis is the character `…` there, not three dots, and so it
  is in the translation; a trailing colon stays a colon, no colon is added where the source has none.
- Standard macOS menu items (Services, Hide Others, Show Toolbar, Substitutions, Zoom, ...) take the wording of macOS:
  "Dienste", "Andere ausblenden", "Symbolleiste einblenden", "Ersetzungen", "Zoomen". Only a tab is "Reiter" there too
  ("Reiter schließen").
- "Relocate" (change the paths of the tracks of a playlist) is "Pfade ersetzen"; "Quellpfad", "Zielpfad".
- Vectorscope: "Persistence" - "Nachleuchten", "Graticule" - "Raster", "Trace color" - "Linienfarbe".
- Use "Ordner" for a folder, not "Verzeichnis". Use "aktivieren / deaktivieren", not "einschalten / ausschalten".
- Use "Plugin" (not "Erweiterung") and "Voreinstellung" (not "Profil") everywhere; "Erweiterung" is not used for
  file extensions either (see "extension").
- Use "Befehl" for a command (also "Shell-Befehl"), not "Kommando"; "Kommandozeile" is only for the command line.
- Use "Tag" for a tag stored in a file (ID3v2, APEv2, ...) and "Metadaten" for the track information in general.
- Use "auswählen" for choosing from a dialog or a list, and "Auswahl" for the selection of tracks in a playlist.
- Use "Schaltfläche" for a button (not "Knopf") and "Symbol" for an icon.
- Capitalization follows German rules (nouns capitalized), not the English title case of some source strings.
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.
- Quotation marks: keep the ones of the source (`"`), do not mix with „“ inside one string.

## Player and playback

| English | Deutsch | Notes |
|---|---|---|
| playback | Wiedergabe | "Scroll Follows Playback" - "Bildlauf folgt Wiedergabe" |
| play | Abspielen | button / menu verb |
| pause | Pause | verb "Pausieren"; state "Pausiert" |
| stop | Stopp | button; verb "Anhalten"; state "Angehalten"; not "gestoppt", not "beenden" |
| previous | Vorheriger | agrees with "Titel": "Vorheriger Titel"; "Vorheriges Album" |
| next | Nächster | agrees with "Titel": "Nächster Titel"; "Nächstes Album" |
| shuffle | Zufallsmodus | mode name |
| random | Zufällig | mode name; "Zufällige Titel" in the plural |
| repeat | Wiederholen | mode name; noun "Wiederholung" |
| playback queue | Wiedergabewarteschlange | short form "Warteschlange" in actions |
| seek | Springen | "1 s vorwärts springen" |
| seekbar | Fortschrittsbalken | |
| volume | Lautstärke | |
| volume bar | Lautstärkeregler | |
| playing | Wiedergegeben | "Playing Track" - "Wiedergegebener Titel"; not "Aktueller Titel" (that is "current") |
| current | Aktuell | "Nach aktuellem Titel anhalten" |
| player | Player | the Player section of preferences; "DeaDBeeF" for the application |
| equalizer | Equalizer | |
| preamp | Vorverstärker | |
| band | Band | an EQ band; "Zero Bands" - "Bänder zurücksetzen"; "Band" as a music group is the same word |
| gain | Gain | "Album-Gain", "Titel-Gain"; "Verstärkung" only in prose |
| spectrum | Spektrum | |
| oscilloscope | Oszilloskop | |
| visualization | Visualisierung | |

## Media and metadata

| English | Deutsch | Notes |
|---|---|---|
| track | Titel | masculine; plural "Titel"; not "Stück", "Track" or "Lied" for a track |
| album | Album | plural "Alben" |
| artist | Künstler | not "Interpret" |
| album artist | Album-Künstler | |
| title | Titel | same word as track; for a window title bar see "title bar" |
| track number | Titelnummer | short "Titelnr." in a column header |
| disc number | CD-Nummer | |
| year | Jahr | |
| date | Datum | |
| genre | Genre | |
| composer | Komponist | |
| comment | Kommentar | |
| duration | Dauer | |
| length | Dauer | same as duration |
| bitrate | Bitrate | |
| sample rate | Sample-Rate | not "Abtastrate", not "Samplerate" |
| bit depth | Bit-Tiefe | |
| channels | Kanäle | |
| codec | Codec | |
| album art | Titelbild | "Cover art" - "Titelbild"; "Cover" only for the Front/Back Cover picture types |
| tag | Tag | plural "Tags"; not "Metadaten" |
| metadata | Metadaten | |
| field | Feld | |
| value | Wert | |
| properties | Eigenschaften | |
| ReplayGain | ReplayGain | not translated |
| scan | Scan | verb "scannen"; "Wird gescannt…" |

## Playlist and files

| English | Deutsch | Notes |
|---|---|---|
| playlist | Wiedergabeliste | not "Abspielliste" |
| playlist tabs | Reiter für Wiedergabelisten | |
| file | Datei | plural "Dateien" |
| CUE sheet | CUE-Sheet | plural "CUE-Sheets" |
| folder | Ordner | not "Verzeichnis" |
| location | Ort | a URL is "Web-Adresse" in "Add Location" ("Web-Adresse hinzufügen"); "Speicherort" is not used |
| add | Hinzufügen | |
| remove | Entfernen | out of a list; "Aus Liste entfernen" |
| delete | Löschen | from disk; "Delete from Disk" - "Vom Datenträger löschen" |
| clear | Leeren | "Wiedergabeliste leeren"; not "Alle entfernen" |
| open | Öffnen | |
| load | Laden | |
| save | Speichern | |
| rename | Umbenennen | |
| new | Neu | agree in gender: "Neue Wiedergabeliste", "Neuer Reiter", "Neues Layout" |
| edit | Bearbeiten | |
| copy | Kopieren | |
| cut | Ausschneiden | |
| paste | Einfügen | |
| crop | Freistellen | "Crop Selected" - "Auswahl freistellen" |
| select | Auswählen | choosing from a dialog or a list; not "wählen" |
| selection | Auswahl | tracks in a playlist |
| select all | Alle auswählen | |
| deselect all | Alle abwählen | |
| invert selection | Auswahl umkehren | |
| sort | Sortieren | |
| group by | Gruppieren nach | |
| ascending | Aufsteigend | |
| descending | Absteigend | |
| search | Suche | the noun; the verb is "Suchen" ("Find" - "Suchen") |
| find | Suchen | |
| import | Importieren | |
| export | Exportieren | |
| media library | Medienbibliothek | |
| supported formats | Unterstützte Formate | |
| symlink | Verknüpfung | "Follow symlinks" - "Verknüpfungen folgen" |

## Settings and dialogs

| English | Deutsch | Notes |
|---|---|---|
| preferences | Einstellungen | the main window and menu item in GTKUI |
| settings | Einstellungen | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | Konfigurieren | |
| configuration | Konfiguration | |
| default | Standard | "Standardwerte" for default values; not "Vorgabe" |
| reset to defaults | Auf Standardwerte zurücksetzen | |
| preset | Voreinstellung | EQ, DSP and encoder presets; not "Profil" |
| plugin | Plugin | plural "Plugins"; not "Erweiterung" |
| output | Ausgabe | "Output plugin" - "Ausgabe-Plugin" |
| input | Eingabe | |
| device | Gerät | |
| enable | Aktivieren | not "einschalten" |
| disable | Deaktivieren | not "ausschalten" |
| disabled | Deaktiviert | |
| on | An | |
| off | Aus | |
| custom | Benutzerdefiniert | agree in gender: "Benutzerdefinierte Farbe", "Benutzerdefiniertes Symbol"; not "Eigene", not "Standard" |
| built-in | Integriert | not "Intern" |
| override | Überschreiben | |
| apply | Anwenden | |
| ok | OK | |
| cancel | Abbrechen | |
| close | Schließen | |
| quit | Beenden | |
| help | Hilfe | |
| about | Über | |
| changelog | Änderungsprotokoll | |
| license | Lizenz | "Copyright" stays "Copyright" |
| translators | Übersetzer | |
| language | Sprache | |
| appearance | Aussehen | |
| color | Farbe | |
| font | Schrift | |
| size | Größe | |
| bold | Fett | no colon unless the source has one |
| italic | Kursiv | no colon unless the source has one |
| alignment | Ausrichtung | |
| left | Linksbündig | alignment |
| right | Rechtsbündig | alignment |
| center | Mittig | alignment |
| icon | Symbol | not "Icon" |
| label | Beschriftung | a button / widget label only; not for tags |
| name | Name | |
| type | Typ | |
| format | Format | |
| hotkeys | Tastenkombinationen | |
| key combination | Tastenkombination | |
| action | Aktion | |
| proxy | Proxy | |
| server | Server | |
| network | Netzwerk | |
| username | Benutzername | |
| password | Passwort | |
| port | Port | |
| address | Adresse | |
| command line | Kommandozeile | |
| extension | Dateiendung | file extension; never "Erweiterung" |
| thread | Thread | |
| pixels | Pixel | |

## UI elements

| English | Deutsch | Notes |
|---|---|---|
| window | Fenster | |
| menu | Menü | |
| button | Schaltfläche | not "Knopf" |
| tab | Reiter | |
| column | Spalte | |
| status bar | Statusleiste | |
| title bar | Titelleiste | |
| system tray | Infobereich | not "Systemleiste", "Systemtray" |
| tray | Infobereich | |
| layout | Layout | "UI layout" - "Oberflächen-Layout" |
| design mode | Designmodus | |
| widget | Widget | |
| splitter | Trennlinie | |
| box | Box | "HBox", "VBox" are not translated |
| log | Protokoll | not "Log" |
| drag and drop | Ziehen und Ablegen | |
| toolbar | Symbolleiste | as in macOS: "Symbolleiste einblenden" |

## Conversion and processing

| English | Deutsch | Notes |
|---|---|---|
| converter | Umwandler | not "Konverter" |
| convert | Umwandeln | not "konvertieren" |
| encoder | Encoder | |
| DSP | DSP | not translated |
| chain | Kette | |
| pipe | Pipe | |
| temporary file | Temporäre Datei | |
| source | Quelle | "Quelldatei" for a source file |
| clipping | Clipping | |

## Common messages

| English | Deutsch | Notes |
|---|---|---|
| error | Fehler | |
| warning | Warnung | |
| info | Info | |
| failed to ... | Fehler beim ... | "Fehler beim Speichern ..." |
| invalid value | Ungültiger Wert | |
| nothing is selected | Nichts ausgewählt | |
| do you really want to ...? | ... wirklich ...? | |
| loading... | Wird geladen… | |
| saving... | Wird gespeichert… | |
| scanning... | Wird gescannt… | |
| none | Kein | in a list of options, agreeing with the noun: "Kein", "Keine"; not "Nichts" |
| all | Alle | "Alle Dateien" |
| single | Einzeln | "Single Value" - "Einzelner Wert" |
| multiple | Mehrere | "Edit Multiple Tracks" - "Mehrere Titel bearbeiten" |
| untitled | Unbenannt | "Unbenannter Encoder"; not "Neu" |
| recommended | Empfohlen | |
