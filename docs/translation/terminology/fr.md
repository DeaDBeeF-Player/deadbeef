# Terminology: French (fr)

The French translation of the terms in [en.md](en.md). The sections and the terms are in the same order as in
`en.md`. Use these translations in every UI string, in every grammatical form (gender, number agreement).

## Style rules

- Address the user formally, with "vous" (e.g. "Voulez-vous vraiment quitter ?").
- Use sentence case, also where the English source has title case. Keep mnemonic underscores (`_Fichier`) and format specifiers (`%s`, `%d`) as in the source.
- Take the trailing punctuation from the source: the ellipsis is the character `…` there, not three dots, and so it is in the translation. A trailing colon stays a colon.
- The standard macOS menu items take Apple's wording, also where it differs from this list ("Minimiser", "Réduire/agrandir" for "Zoom").
- "Relocate" (change the paths of moved files) is "relocaliser"; its source and destination paths are "chemin source" and "chemin de destination".
- "File Manager" is only put into "Show in %@" and similar texts, so it has the article: "le gestionnaire de fichiers".
- Put a no-break space (U+00A0) before `:`, `?`, `!`, `;` and inside guillemets: `Nom :`, `« Appliquer »`, `Continuer ?`.
- Use the typographic apostrophe `’` (e.g. `l’album`, `d’erreur`), as the existing catalog does.
- Buttons and menu items use the infinitive: "Ajouter", "Enregistrer", "Ouvrir". Short labels may be nouns ("Lecture", "Pause").
- Status states use the participle: "En pause", "Arrêté".
- Error messages "Failed to ..." are translated as "Impossible de ..." (infinitive), e.g. "Impossible d’enregistrer la disposition".
- Use "activer / désactiver" for enable / disable.
- Use "retirer" when an item is only taken out of a list, and "supprimer" when data is destroyed (from disk, a preset, a command).
- Use "choisir" for choosing from a dialog or a list, and "sélectionner" for the selection of tracks in a playlist.
- Use "modifier" for the verb edit (not "éditer"); the menu "Edit" is "Édition".
- Use "piste" for a track and "morceau" only where the source says "song".
- Shell commands are "commandes shell", not "commandes d’interface" ("interface" means the UI).
- Do not translate product and format names: DeaDBeeF, DSP, ReplayGain, ID3v1/ID3v2, APEv2, FLAC, MP3, URL, HTTP.

## Player and playback

| English | Français | Notes |
|---|---|---|
| playback | lecture | |
| play | lire | button / menu noun: "Lecture" |
| pause | pause | verb "mettre en pause"; state: "En pause" |
| stop | arrêter | button noun: "Arrêt"; state: "Arrêté" |
| previous | précédent | |
| next | suivant | |
| shuffle | mélange | mode name; "Mélange - Pistes"; not "aléatoire" (that is random) |
| random | aléatoire | mode name; "Pistes aléatoires" |
| repeat | répétition | mode name; "Mode répétition" |
| playback queue | file d’attente de lecture | "Play Next" - "Lecture suivante", "Play Later" - "Lecture différée" |
| seek | positionnement | verbs: "Avancer de ...", "Reculer de ..." |
| seekbar | barre de lecture | |
| volume | volume | |
| volume bar | barre de volume | |
| playing | en cours de lecture | "Playing Track" - "Piste en cours de lecture" |
| current | actuel | "la piste actuelle", "l’album actuel" |
| player | lecteur | |
| equalizer | égaliseur | |
| preamp | préampli | |
| band | bande | an EQ band; "Zero Bands" - "Bandes à zéro" |
| gain | gain | |
| spectrum | spectre | |
| oscilloscope | oscilloscope | |
| visualization | visualisation | |

## Media and metadata

| English | Français | Notes |
|---|---|---|
| track | piste | feminine; plural "pistes"; not "titre", "plage" |
| album | album | |
| artist | artiste | |
| album artist | artiste de l’album | |
| title | titre | |
| track number | numéro de piste | |
| disc number | numéro de disque | |
| year | année | |
| date | date | |
| genre | genre | |
| composer | compositeur | |
| comment | commentaire | |
| duration | durée | |
| length | durée | same as duration |
| bitrate | débit binaire | |
| sample rate | fréquence d’échantillonnage | not "taux" |
| bit depth | profondeur de bits | |
| channels | canaux | |
| codec | codec | |
| album art | pochette | "Album Art" - "Pochette de l’album"; not "couverture" |
| tag | balise | |
| metadata | métadonnées | |
| field | champ | |
| value | valeur | |
| properties | propriétés | |
| ReplayGain | ReplayGain | not translated |
| scan | analyse | verb: "analyser" |

## Playlist and files

| English | Français | Notes |
|---|---|---|
| playlist | liste de lecture | not "playlist" |
| playlist tabs | onglets des listes de lecture | |
| file | fichier | |
| CUE sheet | cuesheet | "cuesheet (CUE)" in longer texts |
| folder | dossier | not "répertoire" |
| location | emplacement | a URL is "URL" |
| add | ajouter | |
| remove | retirer | out of a list |
| delete | supprimer | from disk; "Delete from Disk" - "Supprimer du disque" |
| clear | effacer | |
| open | ouvrir | |
| load | charger | |
| save | enregistrer | not "sauvegarder" |
| rename | renommer | |
| new | nouveau | agree in gender: "Nouvelle liste de lecture" |
| edit | modifier | menu: "Édition"; not "éditer" |
| copy | copier | |
| cut | couper | |
| paste | coller | |
| crop | conserver la sélection | |
| select | choisir | choosing from a dialog or a list |
| selection | sélection | tracks in a playlist; verb "sélectionner" |
| select all | tout sélectionner | |
| deselect all | tout désélectionner | |
| invert selection | inverser la sélection | |
| sort | trier | noun: "tri" |
| group by | grouper par | |
| ascending | ascendant | |
| descending | descendant | |
| search | rechercher | noun: "recherche" |
| find | rechercher | |
| import | importer | |
| export | exporter | |
| media library | médiathèque | |
| supported formats | formats pris en charge | |
| symlink | lien symbolique | |

## Settings and dialogs

| English | Français | Notes |
|---|---|---|
| preferences | préférences | the main window and menu item in GTKUI |
| settings | paramètres | a plugin or a dialog; the main window and menu item in CocoaUI |
| configure | configurer | |
| configuration | configuration | |
| default | par défaut | |
| reset to defaults | restaurer les paramètres par défaut | |
| preset | préréglage | |
| plugin | greffon | plural "greffons"; not "plugin", "module" |
| output | sortie | "Output plugin" - "Greffon de sortie" |
| input | entrée | |
| device | périphérique | |
| enable | activer | |
| disable | désactiver | |
| disabled | désactivé | |
| on | activé | |
| off | désactivé | |
| custom | personnalisé | agree in gender |
| built-in | intégré | |
| override | redéfinir | |
| apply | appliquer | |
| ok | valider | "_Valider" for the OK button, as in the existing catalog |
| cancel | annuler | |
| close | fermer | |
| quit | quitter | |
| help | aide | |
| about | à propos | |
| changelog | notes de version | |
| license | licence | |
| translators | traducteurs | |
| language | langue | |
| appearance | apparence | |
| color | couleur | |
| font | police | |
| size | taille | |
| bold | gras | |
| italic | italique | |
| alignment | alignement | |
| left | gauche | alignment |
| right | droite | alignment |
| center | centre | alignment |
| icon | icône | |
| label | étiquette | a button / widget label only; not for tags |
| name | nom | |
| type | type | |
| format | format | |
| hotkeys | raccourcis clavier | |
| key combination | combinaison de touches | |
| action | action | |
| proxy | serveur mandataire | |
| server | serveur | |
| network | réseau | |
| username | nom d’utilisateur | |
| password | mot de passe | |
| port | port | |
| address | adresse | |
| command line | ligne de commande | |
| extension | extension | |
| thread | fil d’exécution | "Nombre de fils" in short labels |
| pixels | pixels | |

## UI elements

| English | Français | Notes |
|---|---|---|
| window | fenêtre | |
| menu | menu | |
| button | bouton | |
| tab | onglet | |
| column | colonne | |
| status bar | barre d’état | "état" for status, not "statut" |
| title bar | barre de titre | |
| system tray | zone de notification | |
| tray | zone de notification | |
| layout | disposition | "UI layout" - "disposition de l’interface" |
| design mode | mode design | |
| widget | widget | |
| splitter | séparateur | also for "divider"; its two parts are "volets" |
| box | conteneur | "HBox" - "Conteneur horizontal", "VBox" - "Conteneur vertical"; not "case" |
| log | journal | |
| drag and drop | glisser-déposer | |
| toolbar | barre d’outils | |

## Conversion and processing

| English | Français | Notes |
|---|---|---|
| converter | convertisseur | |
| convert | convertir | |
| encoder | codeur | not "encodeur" |
| DSP | DSP | not translated |
| chain | chaîne | |
| pipe | tube | |
| temporary file | fichier temporaire | |
| source | source | "fichier source" for a source file |
| clipping | saturation | |

## Common messages

| English | Français | Notes |
|---|---|---|
| error | erreur | |
| warning | avertissement | |
| info | infos | |
| failed to ... | impossible de ... | |
| invalid value | valeur non valide | |
| nothing is selected | rien n’a été sélectionné | |
| do you really want to ...? | voulez-vous vraiment ... ? | |
| loading... | chargement en cours... | |
| saving... | enregistrement en cours... | |
| scanning... | analyse en cours... | |
| none | aucun | |
| all | tous | "Tous les fichiers" |
| single | seul / unique | "Single Value" - "Valeur unique", "Single Tracks" - "Pistes seules" |
| multiple | plusieurs | "Edit Multiple Tracks" - "Modifier plusieurs pistes" |
| untitled | sans nom | |
| recommended | recommandé | |
