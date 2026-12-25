# Terminology: Spanish (es)

The Spanish translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (gender and number agreement).
The variant is neutral international Spanish, close to the GNOME / KDE Spanish glossaries.

## Style rules

- Address the user formally, with "usted" (e.g. "¿Seguro que quiere salir?", "Seleccione una carpeta").
- Use sentence case, also where the English source has title case. Keep mnemonic underscores (`_Archivo`) and format specifiers (`%s`, `%d`) as in the source.
- Take the trailing punctuation from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation; a trailing colon stays a colon.
- The standard macOS menu items take Apple's wording, also where it differs from this list ("Buscar siguiente", "Cerrar ventana").
- "Relocate" (change the paths of moved files) is "reubicar"; its source and destination paths are "ruta de origen" and "ruta de destino".
- "File Manager" is only put into "Show in %@" and similar texts, so it has the article: "el gestor de archivos".
- Questions and exclamations take the opening mark: "¿Seguro que quiere salir?".
- Use «guillemets» for quoted names inside sentences, as the existing translation does.
- Buttons and menu items use the infinitive: "Añadir", "Guardar", "Abrir".
- Status states use the participle or a short phrase: "En pausa", "Detenido".
- Error messages "Failed to ..." are translated as "No se ha podido ..." (not "Error al ...").
- Use "activar / desactivar" (not "habilitar / deshabilitar").
- Use "carpeta" for a folder, not "directorio".
- Use "quitar" when an item is only taken out of a list, and "eliminar" when data is destroyed (from disk, tags). Do not use "borrar".
- Use "seleccionar" for choosing from a dialog or a list, and "selección" for the selected tracks in a playlist.
- Use "pista" for a track, not "canción", "tema" or "melodía".
- Use "añadir" (not "agregar"), "comandos" (not "órdenes"), "complemento" (not "plugin"), "archivo" (not "fichero").
- Use "sobrescribir" and "solo" (without accent) as in the current RAE norm.
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Español | Notes |
|---|---|---|
| playback | reproducción | |
| play | reproducir | button / menu verb |
| pause | pausar | state: "En pausa" |
| stop | detener | state: "Detenido"; not "parar" |
| previous | anterior | |
| next | siguiente | |
| shuffle | barajar | mode name and verb: "Barajar pistas", "Barajar álbumes" |
| random | al azar | mode name: "Pistas al azar"; not "aleatorio" |
| repeat | repetir | "Modo de repetición" for the mode, "Repetición desactivada" for the state |
| playback queue | cola de reproducción | "Play Next" - "Reproducir el siguiente", "Play Later" - "Reproducir después" |
| seek | desplazarse | verb; "Seek 5s Forward" - "Avanzar 5 s"; not "buscar" |
| seekbar | barra de posición | not "barra de búsqueda" |
| volume | volumen | |
| volume bar | barra de volumen | |
| playing | en reproducción | "Playing Track" - "Pista en reproducción" |
| current | actual | |
| player | reproductor | |
| equalizer | ecualizador | |
| preamp | preamplificador | |
| band | banda | an EQ band; "Zero Bands" - "Restablecer bandas" |
| gain | ganancia | |
| spectrum | espectro | the "Bar" of the analyzer is "barra", not "compás" |
| oscilloscope | osciloscopio | |
| visualization | visualización | |

## Media and metadata

| English | Español | Notes |
|---|---|---|
| track | pista | feminine; plural "pistas"; not "canción" |
| album | álbum | plural "álbumes" |
| artist | artista | |
| album artist | artista del álbum | |
| title | título | |
| track number | número de pista | short column form: "N.º de pista" |
| disc number | número de disco | |
| year | año | |
| date | fecha | |
| genre | género | |
| composer | compositor | |
| comment | comentario | |
| duration | duración | |
| length | duración | same as duration; "Longitud" only for a buffer |
| bitrate | tasa de bits | |
| sample rate | frecuencia de muestreo | not "tasa de muestreo" |
| bit depth | profundidad de bits | |
| channels | canales | |
| codec | códec | |
| album art | carátula | "Cover art" - "Carátula"; not "arte de tapa" |
| tag | etiqueta | |
| metadata | metadatos | |
| field | campo | |
| value | valor | |
| properties | propiedades | |
| ReplayGain | ReplayGain | not translated |
| scan | analizar | noun: "análisis"; "Analizando…"; not "explorar", "escanear" |

## Playlist and files

| English | Español | Notes |
|---|---|---|
| playlist | lista de reproducción | not just "lista" |
| playlist tabs | pestañas de la lista de reproducción | |
| file | archivo | not "fichero" |
| CUE sheet | hoja CUE | |
| folder | carpeta | not "directorio" |
| location | ubicación | a URL is "URL" |
| add | añadir | not "agregar" |
| remove | quitar | out of a list |
| delete | eliminar | from disk; "Delete from Disk" - "Eliminar del disco"; not "borrar" |
| clear | vaciar | a playlist or the log |
| open | abrir | |
| load | cargar | |
| save | guardar | |
| rename | renombrar | |
| new | nuevo | agree in gender: "Lista de reproducción nueva", "Pestaña nueva" |
| edit | editar | |
| copy | copiar | |
| cut | cortar | |
| paste | pegar | |
| crop | recortar | "Crop Selected" - "Recortar la selección" |
| select | seleccionar | choosing from a dialog or a list |
| selection | selección | tracks in a playlist |
| select all | seleccionar todo | |
| deselect all | deseleccionar todo | |
| invert selection | invertir la selección | |
| sort | ordenar | noun: "ordenación"; not "clasificar" |
| group by | agrupar por | |
| ascending | ascendente | |
| descending | descendente | |
| search | buscar | "find" is also "buscar" |
| find | buscar | same as search |
| import | importar | |
| export | exportar | |
| media library | biblioteca multimedia | |
| supported formats | formatos compatibles | |
| symlink | enlace simbólico | |

## Settings and dialogs

| English | Español | Notes |
|---|---|---|
| preferences | preferencias | the main window and menu item in GTKUI |
| settings | ajustes | a plugin or a dialog; the main window and menu item in CocoaUI; not "configuración" |
| configure | configurar | |
| configuration | configuración | |
| default | predeterminado | "por defecto" only where an adjective does not fit |
| reset to defaults | restablecer los valores predeterminados | |
| preset | preajuste | also for EQ presets; not "ajustes" |
| plugin | complemento | plural "complementos"; not "plugin" |
| output | salida | "Output plugin" - "Complemento de salida" |
| input | entrada | |
| device | dispositivo | |
| enable | activar | not "habilitar" |
| disable | desactivar | not "deshabilitar" |
| disabled | desactivado | |
| on | activado | |
| off | desactivado | |
| custom | personalizado | agree in gender and number |
| built-in | incorporado | |
| override | reemplazar | |
| apply | aplicar | |
| ok | Aceptar | |
| cancel | cancelar | |
| close | cerrar | |
| quit | salir | |
| help | ayuda | |
| about | acerca de | |
| changelog | registro de cambios | the compound is distinct from "registro" (log) |
| license | licencia | |
| translators | traductores | |
| language | idioma | |
| appearance | apariencia | |
| color | color | |
| font | fuente | |
| size | tamaño | |
| bold | negrita | |
| italic | cursiva | |
| alignment | alineación | |
| left | izquierda | alignment |
| right | derecha | alignment |
| center | centro | alignment |
| icon | icono | not "ícono" |
| label | rótulo | a button / widget label only; not "etiqueta" (that is a tag) |
| name | nombre | |
| type | tipo | |
| format | formato | |
| hotkeys | atajos de teclado | |
| key combination | combinación de teclas | |
| action | acción | |
| proxy | proxy | |
| server | servidor | |
| network | red | |
| username | nombre de usuario | |
| password | contraseña | |
| port | puerto | |
| address | dirección | |
| command line | línea de comandos | not "línea de órdenes" |
| extension | extensión | |
| thread | hilo | |
| pixels | píxeles | |

## UI elements

| English | Español | Notes |
|---|---|---|
| window | ventana | |
| menu | menú | |
| button | botón | |
| tab | pestaña | |
| column | columna | |
| status bar | barra de estado | |
| title bar | barra de título | |
| system tray | bandeja del sistema | |
| tray | bandeja | |
| layout | diseño | "UI layout" - "diseño de la interfaz" |
| design mode | modo de diseño | |
| widget | widget | plural "widgets"; masculine; not "control" |
| splitter | divisor | also for "divider"; its two parts are "paneles" |
| box | contenedor | "HBox" - "Contenedor horizontal", "VBox" - "Contenedor vertical" |
| log | registro | |
| drag and drop | arrastrar y soltar | |
| toolbar | barra de herramientas | |

## Conversion and processing

| English | Español | Notes |
|---|---|---|
| converter | conversor | not "convertidor" |
| convert | convertir | |
| encoder | codificador | |
| DSP | DSP | not translated |
| chain | cadena | |
| pipe | tubería | |
| temporary file | archivo temporal | |
| source | original | "Archivo original" for a source file; "origen" for a mode |
| clipping | recorte | |

## Common messages

| English | Español | Notes |
|---|---|---|
| error | error | |
| warning | aviso | not "alerta" |
| info | información | |
| failed to ... | no se ha podido ... | |
| invalid value | valor no válido | |
| nothing is selected | no se ha seleccionado nada | |
| do you really want to ...? | ¿seguro que quiere ...? | |
| loading... | cargando... | |
| saving... | guardando... | |
| scanning... | analizando... | |
| none | ninguno | agree in gender: "Ninguna" |
| all | todos | "Todos los archivos"; agree in gender |
| single | único | "Single Value" - "Valor único" |
| multiple | varios | "Edit Multiple Tracks" - "Editar varias pistas"; not "múltiples" |
| untitled | sin nombre | |
| recommended | recomendado | agree in gender: "2.3 (recomendada)" |
