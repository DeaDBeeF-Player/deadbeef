# Terminology: Brazilian Portuguese (pt_BR)

The Brazilian Portuguese translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (number, gender agreement).

## Style rules

- Address the user formally/neutrally, avoiding "tu"; prefer impersonal phrasing or "você" (e.g. "Deseja realmente sair?").
- Use sentence case, like the English source ("Lista de reprodução", not "Lista de Reprodução"). Keep mnemonic underscores (`_Arquivo`) and format specifiers (`%s`, `%d`) as in the source.
- Take the trailing punctuation from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation; a trailing colon stays a colon.
- Buttons and menu items use the infinitive: "Adicionar", "Salvar", "Abrir".
- Status states use the participle: "Pausado", "Parado".
- Error messages "Failed to ..." are translated as "Falha ao ..." (infinitive after "Falha ao").
- Use "habilitar / desabilitar" for enable / disable (the term already used throughout the catalog).
- "Faixa" is feminine: "Próxima", "Anterior", "Faixa atual". "Álbum" is masculine.
- Use "pasta" for a folder, not "diretório".
- Use "remover" when an item is only taken out of a list, and "excluir" when data is destroyed (from disk, tags).
- Use "selecionar" for choosing from a dialog or a list, and "seleção" for the selection of tracks in a playlist.
- Use "música" only where the English source says "song"; the English "track" is always "faixa".
- Use Brazilian spelling and vocabulary: "arquivo" (not "ficheiro"), "tela", "mouse", "usuário", "salvar" (not "guardar").
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.
- Established technical loanwords stay as they are: plugin, codec, pipe, widget, layout, thread, buffer, proxy, scrobbler.

## Player and playback

| English | Português (Brasil) | Notes |
|---|---|---|
| playback | reprodução | |
| play | reproduzir | button / menu verb; not "tocar" |
| pause | pausar | state: "Pausado" |
| stop | parar | state: "Parado" |
| previous | anterior | feminine, agrees with "faixa" |
| next | próxima | feminine, agrees with "faixa" |
| shuffle | embaralhar | mode name: "Embaralhar" |
| random | aleatória | mode name; "Faixas aleatórias" in the plural |
| repeat | repetir | mode name: "Repetir"; "Repetir tudo", "Repetir faixa" |
| playback queue | fila de reprodução | "Play Next" - "Reproduzir em seguida", "Play Later" - "Reproduzir depois" |
| seek | busca | verb: "buscar" |
| seekbar | barra de busca | |
| volume | volume | |
| volume bar | barra de volume | |
| playing | em reprodução | "Playing Track" - "Faixa em reprodução" |
| current | atual | |
| player | reprodutor | not "aplicação" |
| equalizer | equalizador | |
| preamp | pré-amplificação | |
| band | banda | an EQ band; "Zero Bands" - "Zerar bandas" |
| gain | ganho | |
| spectrum | espectro | |
| oscilloscope | osciloscópio | |
| visualization | visualização | |

## Media and metadata

| English | Português (Brasil) | Notes |
|---|---|---|
| track | faixa | feminine; not "música" |
| album | álbum | |
| artist | artista | |
| album artist | artista do álbum | |
| title | título | |
| track number | número da faixa | |
| disc number | número do disco | |
| year | ano | |
| date | data | |
| genre | gênero | |
| composer | compositor | |
| comment | comentário | |
| duration | duração | |
| length | duração | same as duration |
| bitrate | taxa de bits | |
| sample rate | taxa de amostragem | |
| bit depth | profundidade de bits | |
| channels | canais | |
| codec | codec | |
| album art | capa do álbum | "Cover art" - "Capa" |
| tag | etiqueta | |
| metadata | metadados | |
| field | campo | |
| value | valor | |
| properties | propriedades | |
| ReplayGain | ReplayGain | not translated |
| scan | verificação | verb: "verificar" |

## Playlist and files

| English | Português (Brasil) | Notes |
|---|---|---|
| playlist | lista de reprodução | not just "lista"; lowercase after the first word |
| playlist tabs | abas da lista de reprodução | |
| file | arquivo | |
| CUE sheet | cuesheet | feminine; "cuesheet (CUE)" in longer texts |
| folder | pasta | not "diretório" |
| location | local | a URL is "URL" |
| add | adicionar | |
| remove | remover | out of a list |
| delete | excluir | from disk; "Delete from Disk" - "Excluir do disco" |
| clear | limpar | |
| open | abrir | |
| load | carregar | |
| save | salvar | |
| rename | renomear | |
| new | novo | agree in gender: "Nova lista de reprodução", "Nova aba" |
| edit | editar | |
| copy | copiar | |
| cut | recortar | |
| paste | colar | |
| crop | manter apenas a seleção | |
| select | selecionar | choosing from a dialog or a list |
| selection | seleção | tracks in a playlist |
| select all | selecionar tudo | |
| deselect all | desmarcar tudo | |
| invert selection | inverter seleção | |
| sort | ordenar | noun: "ordenação" |
| group by | agrupar por | |
| ascending | crescente | |
| descending | decrescente | |
| search | pesquisar | noun: "pesquisa" |
| find | procurar | |
| import | importar | |
| export | exportar | |
| media library | biblioteca de mídia | |
| supported formats | formatos suportados | |
| symlink | link simbólico | |

## Settings and dialogs

| English | Português (Brasil) | Notes |
|---|---|---|
| preferences | preferências | the main window and menu item in GTKUI |
| settings | configurações | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | configurar | |
| configuration | configuração | |
| default | padrão | |
| reset to defaults | restaurar padrões | |
| preset | predefinição | |
| plugin | plugin | plural "plugins" |
| output | saída | "Output plugin" - "Plugin de saída" |
| input | entrada | |
| device | dispositivo | |
| enable | habilitar | |
| disable | desabilitar | |
| disabled | desabilitado | |
| on | ligado | short form in a list |
| off | desligado | short form in a list |
| custom | personalizado | agree in gender |
| built-in | integrado | |
| override | sobrepor | not "sobrepujar" |
| apply | aplicar | |
| ok | OK | |
| cancel | cancelar | |
| close | fechar | |
| quit | sair | |
| help | ajuda | |
| about | sobre | |
| changelog | registro de alterações | |
| license | licença | |
| translators | tradutores | |
| language | idioma | |
| appearance | aparência | |
| color | cor | |
| font | fonte | |
| size | tamanho | |
| bold | negrito | |
| italic | itálico | |
| alignment | alinhamento | |
| left | esquerda | alignment |
| right | direita | alignment |
| center | centro | alignment |
| icon | ícone | |
| label | rótulo | a button / widget label only; not for tags |
| name | nome | |
| type | tipo | |
| format | formato | |
| hotkeys | teclas de atalho | |
| key combination | combinação de teclas | |
| action | ação | |
| proxy | proxy | |
| server | servidor | |
| network | rede | |
| username | nome de usuário | |
| password | senha | |
| port | porta | |
| address | endereço | |
| command line | linha de comando | |
| extension | extensão | |
| thread | thread | |
| pixels | pixels | |

## UI elements

| English | Português (Brasil) | Notes |
|---|---|---|
| window | janela | |
| menu | menu | |
| button | botão | |
| tab | aba | |
| column | coluna | |
| status bar | barra de status | |
| title bar | barra de título | |
| system tray | área de notificação | |
| tray | área de notificação | |
| layout | layout | |
| design mode | modo de design | |
| widget | widget | |
| splitter | divisor | |
| box | contêiner | "HBox" - "Contêiner horizontal", "VBox" - "Contêiner vertical" |
| log | registro | "Log Viewer" - "Visualizador de registros" |
| drag and drop | arrastar e soltar | |
| toolbar | barra de ferramentas | |

## Conversion and processing

| English | Português (Brasil) | Notes |
|---|---|---|
| converter | conversor | |
| convert | converter | |
| encoder | codificador | |
| DSP | DSP | not translated |
| chain | cadeia | not "corrente" |
| pipe | pipe | |
| temporary file | arquivo temporário | |
| source | origem | "arquivo de origem" for a source file; "formato original" for keeping the format |
| clipping | clipping | |

## Common messages

| English | Português (Brasil) | Notes |
|---|---|---|
| error | erro | |
| warning | aviso | not "alerta" |
| info | informações | |
| failed to ... | falha ao ... | |
| invalid value | valor inválido | |
| nothing is selected | nada está selecionado | |
| do you really want to ...? | deseja realmente ...? | |
| loading... | carregando... | |
| saving... | salvando... | |
| scanning... | verificando... | |
| none | nenhum | |
| all | todos | "Todos os arquivos" |
| single | único | "Single Value" - "Valor único" |
| multiple | múltiplos | "Edit Multiple Tracks" - "Editar várias faixas" |
| untitled | sem título | |
| recommended | recomendado | |
