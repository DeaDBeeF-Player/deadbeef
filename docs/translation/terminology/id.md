# Terminology: Indonesian (id)

The Indonesian translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string. The older translations are not all aligned with this file yet: the
notes say which variants to avoid.

## Style rules

- Address the user as "Anda" (capitalized) and only where the sentence needs it; confirmations are "Anda yakin ingin ...?".
- Menu items, buttons and titles of windows use title case, with "dan", "di", "ke", "dari", "untuk" in lower case
  ("Hapus dari Disk"). Labels, check boxes, values of popups and sentences use sentence case.
- Buttons and menu items use the base verb without "me-": "Tambah", "Simpan", "Hapus". Progress uses "me-": "Memuat…".
- There is no plural form: do not double a noun ("trek", not "trek-trek"), and drop "(s)".
- Keep format specifiers (`%s`, `%d`), `\n`, markup and trailing punctuation as in the source. Take the ellipsis from the
  source: it is the character `…` there, not three dots.
- Put the mnemonic underscore before a letter of the Indonesian word: `_Berkas`, `Tent_ang`.
- Error messages "Failed to ..." are translated as "Gagal ..." ("Gagal menyimpan tata letak").
- The decimal separator is a comma in fixed texts ("44,1 kHz").
- The standard macOS menu items take Apple's wording ("Minikan", "Tampilkan Bar Alat"), but find is always "Cari", not
  "Temukan".
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Bahasa Indonesia | Notes |
|---|---|---|
| playback | pemutaran | the menu "Playback" - "Putar" |
| play | putar | |
| pause | jeda | state: "Diistirahatkan" |
| stop | berhenti | state: "Dihentikan" |
| previous | sebelumnya | |
| next | berikutnya | the button "Next" - "Selanjutnya" |
| shuffle | kocok | mode name |
| random | acak | mode name |
| repeat | ulangi | mode name |
| playback queue | antrean putar | "Play Next" - "Putar Berikutnya", "Play Later" - "Putar Nanti" |
| seek | cari | "Seek 5s Forward" - "Cari 5d Maju" |
| seekbar | bilah pencarian | |
| volume | volume | "Volume Up" - "Besarkan Suara" |
| volume bar | bilah volume | |
| playing | sedang diputar | |
| current | saat ini | "ini" in short menu items: "Current Playlist" - "Daftar Putar Ini" |
| player | pemutar | |
| equalizer | ekualiser | |
| preamp | preamp | |
| band | band | |
| gain | penguatan | |
| spectrum | spektrum | the "Bar" of the analyzer is "batang"; "bilah" is the seekbar, the volume bar and the status bar |
| oscilloscope | osiloskop | |
| visualization | visualisasi | "Spectrogram" - "Spektrogram", "Vectorscope" - "Vektorskop", its "Persistence" - "Persistensi" |

## Media and metadata

| English | Bahasa Indonesia | Notes |
|---|---|---|
| track | trek | |
| album | album | |
| artist | artis | |
| album artist | artis album | |
| title | judul | |
| track number | nomor trek | |
| disc number | nomor cakram | |
| year | tahun | |
| date | tanggal | |
| genre | genre | |
| composer | komponis | not "komposer" |
| comment | komentar | |
| duration | durasi | |
| length | panjang | "durasi" when it is the track's duration |
| bitrate | laju bit | |
| sample rate | laju cuplik | a sample is "cuplikan" |
| bit depth | kedalaman bit | |
| channels | kanal | |
| codec | kodek | |
| album art | gambar sampul album | not "album seni"; "Artwork" - "Gambar Sampul" |
| tag | tag | |
| metadata | metadata | |
| field | ruas | not "kolom", "bidang" |
| value | nilai | |
| properties | properti | |
| ReplayGain | ReplayGain | not translated |
| scan | pindai | |

## Playlist and files

| English | Bahasa Indonesia | Notes |
|---|---|---|
| playlist | daftar putar | |
| playlist tabs | tab daftar putar | |
| file | berkas | not "file" |
| CUE sheet | cuesheet | "cuesheet (CUE)" in longer texts |
| folder | folder | |
| location | lokasi | a path is "jalur" |
| add | tambah | |
| remove | hapus | same word as delete in the existing texts |
| delete | hapus | "Delete from Disk" - "Hapus dari Disk" |
| clear | bersihkan | |
| open | buka | |
| load | muat | |
| save | simpan | |
| rename | ubah nama | |
| new | baru | after the noun: "Daftar Putar Baru" |
| edit | sunting | |
| copy | salin | |
| cut | potong | |
| paste | tempel | |
| crop | crop | |
| select | pilih | |
| selection | pilihan | |
| select all | pilih semua | |
| deselect all | batal pilih semua | |
| invert selection | balikkan pilihan | |
| sort | urutkan | the noun is "pengurutan" |
| group by | kelompokkan menurut | |
| ascending | naik | |
| descending | turun | |
| search | cari | |
| find | cari | |
| import | impor | |
| export | ekspor | |
| media library | pustaka media | |
| supported formats | format yang didukung | |
| symlink | symlink | |

## Settings and dialogs

| English | Bahasa Indonesia | Notes |
|---|---|---|
| preferences | preferensi | the main window and menu item in GTKUI |
| settings | pengaturan | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | konfigurasikan | "Tata" in the existing short buttons |
| configuration | konfigurasi | |
| default | bawaan | not "baku" |
| reset to defaults | reset ke nilai bawaan | |
| preset | pratata | not "preset" |
| plugin | plugin | |
| output | keluaran | |
| input | masukan | |
| device | perangkat | |
| enable | aktifkan | not "fungsikan" |
| disable | nonaktifkan | |
| disabled | dinonaktifkan | |
| on | hidup | |
| off | mati | |
| custom | khusus | not "ubahan" |
| built-in | bawaan | |
| override | timpa | |
| apply | terapkan | |
| ok | OK | |
| cancel | batal | |
| close | tutup | |
| quit | keluar | |
| help | bantuan | |
| about | tentang | |
| changelog | ChangeLog | |
| license | lisensi | |
| translators | penerjemah | |
| language | bahasa | |
| appearance | penampilan | |
| color | warna | |
| font | fonta | |
| size | ukuran | |
| bold | tebal | |
| italic | miring | |
| alignment | perataan | |
| left | kiri | |
| right | kanan | |
| center | tengah | |
| icon | ikon | |
| label | label | |
| name | nama | |
| type | jenis | not "tipe" |
| format | format | |
| hotkeys | tombol pintas | also for "keyboard shortcut" |
| key combination | kombinasi tombol | |
| action | aksi | |
| proxy | proksi | |
| server | server | |
| network | jaringan | |
| username | nama pengguna | |
| password | sandi | |
| port | port | |
| address | alamat | |
| command line | baris perintah | |
| extension | ekstensi | |
| thread | thread | |
| pixels | piksel | |

## UI elements

| English | Bahasa Indonesia | Notes |
|---|---|---|
| window | jendela | |
| menu | menu | |
| button | tombol | |
| tab | tab | |
| column | kolom | |
| status bar | bilah status | |
| title bar | bilah judul | |
| system tray | baki sistem | |
| tray | baki | |
| layout | tata letak | "UI layout" - "tata letak antarmuka" |
| design mode | mode rancangan | |
| widget | widget | |
| splitter | pembelah | also for "divider" |
| box | kotak | "HBox" and "VBox" are not translated |
| log | log | |
| drag and drop | seret dan lepas | |
| toolbar | bar alat | Apple's wording, as is "bar samping" for a sidebar |

## Conversion and processing

| English | Bahasa Indonesia | Notes |
|---|---|---|
| converter | pengonversi | |
| convert | konversi | |
| encoder | enkoder | |
| DSP | DSP | not translated |
| chain | rantai | |
| pipe | pipa | |
| temporary file | berkas sementara | |
| source | sumber | |
| clipping | pemangkasan | |

## Common messages

| English | Bahasa Indonesia | Notes |
|---|---|---|
| error | kesalahan | not "galat" |
| warning | peringatan | |
| info | info | |
| failed to ... | gagal ... | |
| invalid value | nilai tak valid | |
| nothing is selected | tak ada yang dipilih | |
| do you really want to ...? | Anda yakin ingin ...? | |
| loading... | memuat… | |
| saving... | menyimpan… | |
| scanning... | memindai… | |
| none | tak ada | |
| all | semua | |
| single | tunggal | "satu" before a counted noun |
| multiple | beberapa | |
| untitled | tanpa judul | |
| recommended | disarankan | |
