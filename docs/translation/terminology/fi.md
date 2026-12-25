# Terminology: Finnish (fi)

The Finnish translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (case, number).

## Style rules

- Address the user informally, in the second person singular ("Haluatko varmasti lopettaa nyt?").
- Use sentence case: English title case is not copied ("Close Window" - "Sulje ikkuna", not "Sulje Ikkuna"). Some older translations
  still have title case: do not follow them. Keep mnemonic underscores (`_Tiedosto`) and format specifiers (`%s`, `%d`) as in the source.
- The ending is taken from the source: "…" (the character, without a space before it) and the colon stay.
- Buttons and menu items use the imperative: "Lisää", "Tallenna", "Avaa".
- Progress messages use the passive: "Ladataan…", "Tallennetaan…".
- Error messages "Failed to ..." are translated as "... epäonnistui" ("Asettelun tallennus epäonnistui").
- A name in a format specifier cannot be inflected: put it after a noun or a colon ("Näytä sovelluksessa %@", "Muokkaa: %s").
- After a number other than 1 the noun is in the partitive singular: "%d kappale", "%d kappaletta".
- Compounds are written as one word ("soittolista", "esiasetus"); a hyphen joins names and abbreviations ("DSP-esiasetus", "ID3v2-tagi").
- Standard macOS menu items take Apple's wording ("Tuo kaikki eteen", "Kätke muut"). Exception: "paste" is "liitä" everywhere, not Apple's
  "sijoita", so that "Paste and Match Style" agrees with "Paste" in the same menu.
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Suomi | Notes |
|---|---|---|
| playback | toisto | |
| play | soita | |
| pause | tauko | state: "Tauko" |
| stop | pysäytä | state: "Pysäytetty" |
| previous | edellinen | |
| next | seuraava | |
| shuffle | sekoita | |
| random | satunnainen | |
| repeat | uudelleentoisto | |
| playback queue | toistojono | "Play Next" - "Soita seuraavaksi", "Play Later" - "Soita myöhemmin" |
| seek | siirry | |
| seekbar | etsintäpalkki | |
| volume | äänenvoimakkuus | |
| volume bar | äänenvoimakkuuspalkki | |
| playing | soiva | "Playing Track" - "Soiva kappale"; "Now playing" - "Nyt soi" |
| current | nykyinen | "currently playing" - "parhaillaan soiva" |
| player | soitin | |
| equalizer | taajuuskorjain | |
| preamp | esivahvistin | |
| band | kaista | an EQ band; the metadata field (a music group) is "Yhtye" |
| gain | vahvistus | |
| spectrum | spektri | "Spectrum Analyzer" - "Spektrianalysaattori"; its "Bar" is "palkki", not "tahti" |
| oscilloscope | oskilloskooppi | |
| visualization | visualisointi | |

## Media and metadata

| English | Suomi | Notes |
|---|---|---|
| track | kappale | an item of a playlist; "raita" for a track of an album (track number, track gain) |
| album | albumi | |
| artist | artisti | |
| album artist | albumin artisti | |
| title | nimi | the metadata field; "otsikko" for the title of a window or a column |
| track number | raidan numero | |
| disc number | levyn numero | |
| year | vuosi | |
| date | päivämäärä | |
| genre | tyylilaji | |
| composer | säveltäjä | |
| comment | kommentti | |
| duration | kesto | also "Time:" where it shows the length of a track |
| length | pituus | |
| bitrate | bittitaajuus | |
| sample rate | näytteenottotaajuus | |
| bit depth | bittisyvyys | "bits per sample" - "bittiä per näyte" |
| channels | kanavat | |
| codec | koodekki | |
| album art | albumin kuvitus | "Artwork" - "Kansikuva"; "Track Cover Art" - "Kappaleen kansikuva" |
| tag | tagi | |
| metadata | metatiedot | |
| field | kenttä | |
| value | arvo | |
| properties | ominaisuudet | |
| ReplayGain | ReplayGain | not translated |
| scan | skannaa | noun: "skannaus" |

## Playlist and files

| English | Suomi | Notes |
|---|---|---|
| playlist | soittolista | |
| playlist tabs | soittolistan välilehdet | |
| file | tiedosto | |
| CUE sheet | CUE-tiedosto | |
| folder | kansio | |
| location | sijainti | "Relocate" - "Vaihda sijainti" |
| add | lisää | |
| remove | poista | out of a list |
| delete | poista | from disk: "Poista levyltä" |
| clear | tyhjennä | |
| open | avaa | |
| load | lataa | |
| save | tallenna | |
| rename | nimeä uudelleen | |
| new | uusi | |
| edit | muokkaa | |
| copy | kopioi | |
| cut | leikkaa | |
| paste | liitä | not "sijoita" |
| crop | rajaa | |
| select | valitse | |
| selection | valinta | |
| select all | valitse kaikki | |
| deselect all | poista valinta | |
| invert selection | käänteinen valinta | |
| sort | järjestä | noun: "järjestys" |
| group by | ryhmittele | |
| ascending | nouseva | |
| descending | laskeva | |
| search | etsi | |
| find | etsi | |
| import | tuo | |
| export | vie | |
| media library | mediakirjasto | |
| supported formats | tuetut tiedostomuodot | |
| symlink | symbolinen linkki | |

## Settings and dialogs

| English | Suomi | Notes |
|---|---|---|
| preferences | asetukset | the main window and menu item in GTKUI |
| settings | asetukset | same as preferences; a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | tee asetukset | |
| configuration | määritykset | |
| default | oletus | |
| reset to defaults | palauta oletukset | |
| preset | esiasetus | |
| plugin | liitännäinen | |
| output | ulostulo | |
| input | sisääntulo | |
| device | laite | |
| enable | ota käyttöön | |
| disable | poista käytöstä | |
| disabled | pois käytöstä | "Enabled" - "Käytössä" |
| on | päällä | |
| off | pois päältä | |
| custom | mukautettu | |
| built-in | sisäänrakennettu | |
| override | ohita | |
| apply | käytä | |
| ok | OK | |
| cancel | peruuta | |
| close | sulje | |
| quit | lopeta | |
| help | ohje | |
| about | tietoja | "About DeaDBeeF" - "Tietoja ohjelmasta DeaDBeeF" |
| changelog | muutosloki | |
| license | lisenssi | |
| translators | kääntäjät | |
| language | kieli | |
| appearance | ulkoasu | |
| color | väri | |
| font | fontti | |
| size | koko | |
| bold | lihavoitu | |
| italic | kursivoitu | |
| alignment | kohdistus | |
| left | vasen | alignment |
| right | oikea | alignment |
| center | keskitetty | alignment |
| icon | kuvake | |
| label | nimike | |
| name | nimi | |
| type | tyyppi | |
| format | muoto | "tiedostomuoto" for a file format |
| hotkeys | pikanäppäimet | |
| key combination | näppäinyhdistelmä | |
| action | toiminto | |
| proxy | välityspalvelin | |
| server | palvelin | |
| network | verkko | |
| username | käyttäjänimi | |
| password | salasana | |
| port | portti | |
| address | osoite | |
| command line | komentorivi | |
| extension | tiedostopääte | |
| thread | säie | |
| pixels | pikseliä | after a number |

## UI elements

| English | Suomi | Notes |
|---|---|---|
| window | ikkuna | |
| menu | valikko | |
| button | painike | not "nappi" |
| tab | välilehti | |
| column | sarake | |
| status bar | tilapalkki | |
| title bar | otsikkopalkki | |
| system tray | ilmaisinalue | |
| tray | ilmaisinalue | the trash is "roskakori" |
| layout | asettelu | |
| design mode | suunnittelutila | |
| widget | widget | |
| splitter | jakaja | |
| box | laatikko | "HBox", "VBox" are not translated |
| log | loki | |
| drag and drop | vedä ja pudota | |
| toolbar | työkalupalkki | |

## Conversion and processing

| English | Suomi | Notes |
|---|---|---|
| converter | muunnin | "Converter Error" - "Muuntimen virhe" |
| convert | muunna | |
| encoder | enkooderi | not "koodekki" (codec) |
| DSP | DSP | not translated |
| chain | ketju | |
| pipe | putki | |
| temporary file | väliaikaistiedosto | |
| source | lähde | "lähdetiedosto" for a source file |
| clipping | leikkaantuminen | |

## Common messages

| English | Suomi | Notes |
|---|---|---|
| error | virhe | |
| warning | varoitus | |
| info | tiedot | |
| failed to ... | ... epäonnistui | |
| invalid value | virheellinen arvo | |
| nothing is selected | mitään ei ole valittuna | |
| do you really want to ...? | haluatko varmasti ...? | |
| loading... | ladataan… | |
| saving... | tallennetaan… | |
| scanning... | skannataan… | |
| none | ei mitään | |
| all | kaikki | |
| single | yksi | "Single Tracks" - "Yksittäiset raidat" |
| multiple | useat | "Useita arvoja" for multiple values |
| untitled | nimeämätön | |
| recommended | suositeltu | |
