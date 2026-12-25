# Terminology: Ukrainian (uk)

The Ukrainian translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (case, number, gender agreement).

## Style rules

- Address the user formally, with "ви" (e.g. "Ви справді хочете вийти?").
- Use sentence case, also where the English source has title case ("Stop After Current Track" - "Зупинити після поточного треку").
  Keep mnemonic underscores (`_Файл`) and format specifiers (`%s`, `%d`) as in the source.
- Take the ending from the source: the ellipsis is the character `…` where the source has it (not three dots), a trailing colon stays a colon.
- Quotation marks are `"`, as in the source.
- Standard macOS menu items (Services, Hide Others, Substitutions, Zoom, ...) take the wording of macOS: "Сервіси",
  "Сховати решту", "Підстановки", "Оптимізувати".
- "Relocate" (change the path of the tracks of a playlist) is "Змінити розташування"; the source and destination paths are
  "Шлях джерела" and "Шлях призначення".
- Vectorscope: "Persistence" - "Післясвітіння", "Graticule" - "Сітка", "Trace color" - "Колір лінії".
- Buttons and menu items use the infinitive-like imperative form: "Додати", "Зберегти", "Відкрити".
- Status states use the participle: "Призупинено", "Зупинено".
- Error messages "Failed to ..." are translated as "Не вдалося ..." (not "Не можу ...").
- Use "увімкнути / вимкнути" (not "включити / відключити").
- Use "тека" for a folder, not "папка" or "каталог".
- Use "вилучити" when an item is only taken out of a list, and "видалити" when data is destroyed (from disk, tags).
- Use "вибрати" for choosing from a dialog or a list, and "виділити" for the selection of tracks in a playlist.
- Avoid Russian-influenced forms: use "відтворення" (not "програвання"), "тека" (not "папка"), "налаштування" (not "настройки").
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Українська | Notes |
|---|---|---|
| playback | відтворення | not "програвання" |
| play | відтворити | button / menu verb; not "грати" |
| pause | призупинити | state: "Призупинено" |
| stop | зупинити | state: "Зупинено" |
| previous | попередній | masculine, agrees with "трек" |
| next | наступний | masculine, agrees with "трек" |
| shuffle | перемішування | mode name; "Перемішати" as a verb |
| random | випадково | mode name; "Випадкові треки" in the plural |
| repeat | повторення | mode name; the verb is "Повторювати" |
| playback queue | черга відтворення | "Play Next" - "Відтворити наступним", "Play Later" - "Відтворити пізніше" |
| seek | перемотування | |
| seekbar | смуга перемотування | |
| volume | гучність | |
| volume bar | регулятор гучності | |
| playing | відтворюваний | "Playing Track" - "Відтворюваний трек"; not "граючий" |
| current | поточний | |
| player | програвач | |
| equalizer | еквалайзер | |
| preamp | попереднє підсилення | |
| band | смуга | an EQ band; "Zero Bands" - "Обнулити смуги" |
| gain | підсилення | |
| spectrum | спектр | the "Bar" of the analyzer is "стовпчик", not "плитка" |
| oscilloscope | осцилограф | |
| visualization | візуалізація | |

## Media and metadata

| English | Українська | Notes |
|---|---|---|
| track | трек | masculine; plural "треки"; not "доріжка" or "пісня" |
| album | альбом | |
| artist | виконавець | |
| album artist | виконавець альбому | |
| title | назва | not "заголовок" except for a window title bar |
| track number | номер треку | |
| disc number | номер диска | |
| year | рік | |
| date | дата | |
| genre | жанр | |
| composer | композитор | |
| comment | коментар | |
| duration | тривалість | |
| length | тривалість | same as duration |
| bitrate | бітрейт | |
| sample rate | частота дискретизації | |
| bit depth | розрядність | |
| channels | канали | |
| codec | кодек | |
| album art | обкладинка альбому | "Cover art" - "Обкладинка" |
| tag | тег | not "мітка" |
| metadata | метадані | |
| field | поле | |
| value | значення | |
| properties | властивості | |
| ReplayGain | ReplayGain | not translated |
| scan | сканування | verb: "сканувати" |

## Playlist and files

| English | Українська | Notes |
|---|---|---|
| playlist | список відтворення | not "список програвання", not just "список" |
| playlist tabs | вкладки списків відтворення | |
| file | файл | genitive "файлу", plural "файли" |
| CUE sheet | CUE-файл | genitive "CUE-файлу"; not just "список" |
| folder | тека | genitive "теки", plural "теки"; not "папка", "каталог" |
| location | розташування | a URL is "URL" |
| add | додати | |
| remove | вилучити | out of a list |
| delete | видалити | from disk; "Delete from Disk" - "Видалити з диска" |
| clear | очистити | |
| open | відкрити | |
| load | завантажити | |
| save | зберегти | |
| rename | перейменувати | |
| new | новий | agree in gender: "Новий список відтворення", "Нова вкладка" |
| edit | редагувати | |
| copy | копіювати | |
| cut | вирізати | |
| paste | вставити | |
| crop | залишити лише виділене | |
| select | вибрати | choosing from a dialog or a list |
| selection | виділення | tracks in a playlist |
| select all | виділити все | |
| deselect all | зняти виділення | |
| invert selection | інвертувати виділення | |
| sort | сортувати | noun: "сортування" |
| group by | групувати за | |
| ascending | за зростанням | |
| descending | за спаданням | |
| search | пошук | |
| find | знайти | |
| import | імпортувати | |
| export | експортувати | |
| media library | медіатека | not "медіа бібліотека" |
| supported formats | підтримувані формати | |
| symlink | символічне посилання | |

## Settings and dialogs

| English | Українська | Notes |
|---|---|---|
| preferences | параметри | the main window and menu item in GTKUI |
| settings | налаштування | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | налаштувати | |
| configuration | конфігурація | |
| default | типовий | "за замовчуванням" only where an adjective does not fit; not "замовчування" |
| reset to defaults | скинути до типових | |
| preset | пресет | not "типові значення" |
| plugin | плагін | plural "плагіни"; not "втулка", "додаток", "модуль" |
| output | вивід | "Output plugin" - "Плагін виводу" |
| input | вхід | |
| device | пристрій | |
| enable | увімкнути | |
| disable | вимкнути | |
| disabled | вимкнено | |
| on | увімк. | short form in a list |
| off | вимк. | short form in a list |
| custom | власний | agree in gender; "Власне" for neuter |
| built-in | вбудований | |
| override | перевизначити | not "перезаписати" |
| apply | застосувати | |
| ok | OK | |
| cancel | скасувати | |
| close | закрити | |
| quit | вийти | |
| help | довідка | not "допомога" |
| about | про програму | |
| changelog | список змін | |
| license | ліцензія | |
| translators | перекладачі | |
| language | мова | |
| appearance | вигляд | not "поява" |
| color | колір | |
| font | шрифт | |
| size | розмір | |
| bold | жирний | |
| italic | курсив | |
| alignment | вирівнювання | |
| left | по лівому краю | alignment |
| right | по правому краю | alignment |
| center | по центру | alignment |
| icon | піктограма | not "значок", "іконка" |
| label | мітка | a button / widget label only; not for tags |
| name | назва | "ім'я" only for a user name or an identifier |
| type | тип | |
| format | формат | |
| hotkeys | гарячі клавіші | |
| key combination | комбінація клавіш | |
| action | дія | |
| proxy | проксі | |
| server | сервер | |
| network | мережа | |
| username | ім'я користувача | |
| password | пароль | |
| port | порт | |
| address | адреса | |
| command line | командний рядок | not "командна стрічка" |
| extension | розширення | |
| thread | потік | |
| pixels | пікселі | |

## UI elements

| English | Українська | Notes |
|---|---|---|
| window | вікно | |
| menu | меню | |
| button | кнопка | |
| tab | вкладка | |
| column | стовпець | plural "стовпці"; not "колонка" |
| status bar | рядок стану | |
| title bar | рядок заголовка | |
| system tray | системний лоток | |
| tray | лоток | |
| layout | макет | "UI layout" - "макет інтерфейсу" |
| design mode | режим дизайну | |
| widget | віджет | |
| splitter | роздільник | |
| box | контейнер | "HBox" - "Горизонтальний контейнер", "VBox" - "Вертикальний контейнер" |
| log | журнал | |
| drag and drop | перетягування | |
| toolbar | панель інструментів | |

## Conversion and processing

| English | Українська | Notes |
|---|---|---|
| converter | конвертер | not "конвертор" |
| convert | конвертувати | |
| encoder | кодувальник | |
| DSP | DSP | not translated |
| chain | ланцюжок | |
| pipe | канал | |
| temporary file | тимчасовий файл | |
| source | джерело | "вихідний файл" for a source file |
| clipping | кліпінг | |

## Common messages

| English | Українська | Notes |
|---|---|---|
| error | помилка | |
| warning | попередження | |
| info | інформація | |
| failed to ... | не вдалося ... | |
| invalid value | недійсне значення | |
| nothing is selected | нічого не вибрано | |
| do you really want to ...? | ви справді хочете ...? | |
| loading... | завантаження... | |
| saving... | збереження... | |
| scanning... | сканування... | |
| none | немає | |
| all | усі | "Усі файли"; not "Всі" |
| single | один | "Single Value" - "Одне значення" |
| multiple | кілька | "Edit Multiple Tracks" - "Редагувати кілька треків" |
| untitled | без назви | |
| recommended | рекомендовано | |
