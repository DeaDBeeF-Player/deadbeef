#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <deadbeef/deadbeef.h>
#include "../platformfile.h"
#include "scriptable_dsp.h"
#include "scriptable_encoder.h"

static DB_functions_t *deadbeef;

static scriptableStringListItem_t *
scriptableEncoderItemNames (scriptableItem_t *item);

static scriptableStringListItem_t *
scriptableEncoderItemTypes (scriptableItem_t *item);

static scriptableItem_t *
scriptableEncoderCreatePreset (scriptableItem_t *root, const char *type);

static int
scriptableEncoderPresetSave(scriptableItem_t *item);

static int
scriptableEncoderUpdateItem (scriptableItem_t *item);

static int
scriptableEncoderDelete (scriptableItem_t *item);

static int
scriptableEncoderRootRemoveSubItem (scriptableItem_t *item, scriptableItem_t *subItem);

static const char *
_readonlyPrefix(scriptableItem_t *item) {
    return "[Built-in] ";
}

static scriptableOverrides_t scriptableEncoderCallbacks = {
    .readonlyPrefix = _readonlyPrefix,
    .save = scriptableEncoderPresetSave,
    .didUpdateItem = scriptableEncoderUpdateItem,
};

static scriptableOverrides_t scriptableRootCallbacks = {
    .factoryItemNames = scriptableEncoderItemNames,
    .factoryItemTypes = scriptableEncoderItemTypes,
    .createItemOfType = scriptableEncoderCreatePreset,
    .willRemoveChildItem = scriptableEncoderRootRemoveSubItem,
    .isSubItemNameAllowed = scriptableIsPresetNameAllowed,
};

static int
dirent_alphasort (const struct dirent **a, const struct dirent **b) {
    return strcmp ((*a)->d_name, (*b)->d_name);
}

static int
scandir_preset_filter (const struct dirent *ent) {
    char *ext = strrchr (ent->d_name, '.');
    if (ext && !strcasecmp (ext, ".txt")) {
        return 1;
    }
    return 0;
}

static const char *configdialog =
    "property \"File extension\" entry ext \"\";"
    "property \"Encoder command line\" entry encoder \"\";"
    "property \"Data transfer method\" select[3] method 0 \"Pipe (stdin)\" \"Temporary file\" \"Source file\";"
    "property \"ID3v2 version\" select[2] id3v2_version 0 \"2.3\" \"2.4\";"
    "property \"Write ID3v2 tag\" checkbox tag_id3v2 0;"
    "property \"Write ID3v1 tag\" checkbox tag_id3v1 0;"
    "property \"Write APEv2 tag\" checkbox tag_apev2 0;"
    "property \"Write FLAC tag\" checkbox tag_flac 0;"
    "property \"Write OggVorbis tag\" checkbox tag_oggvorbis 0;"
    "property \"Write MP4 tag\" checkbox tag_mp4 0;"
;

void
scriptableEncoderInit(DB_functions_t *_deadbeef) {
    deadbeef = _deadbeef;
}

static scriptableStringListItem_t *
scriptableEncoderItemNames (scriptableItem_t *item) {
    scriptableStringListItem_t *s = scriptableStringListItemAlloc();
    s->str = strdup("EncoderPreset");
    return s;
}

static scriptableStringListItem_t *
scriptableEncoderItemTypes (scriptableItem_t *item) {
    scriptableStringListItem_t *s = scriptableStringListItemAlloc();
    s->str = strdup("EncoderPreset");
    return s;
}

static scriptableItem_t *scriptableEncoderCreateBlankPreset(void) {
    scriptableItem_t *item = scriptableItemAlloc();
    scriptableItemSetOverrides (item, &scriptableEncoderCallbacks);
    scriptableItemSetConfigDialog(item, configdialog);
    return item;
}

static scriptableItem_t *
scriptableEncoderCreatePreset (scriptableItem_t *root, const char *type) {
    // type is ignored, since there's only one preset type
    scriptableItem_t * item = scriptableEncoderCreateBlankPreset();
    scriptableItemSetUniqueNameUsingPrefixAndRoot (item, "New Encoder Preset", root);
    return item;
}


static int
scriptableItemLoadEncoderPreset (scriptableItem_t *preset, const char *name, const char *path) {
    int err = -1;
    FILE *fp = fopen (path, "rt");
    if (!fp) {
        return -1;
    }

    char str[1024];
    while (fgets (str, sizeof (str), fp)) {
        // chomp
        char *cr = str + strlen (str) - 1;
        while (*cr == '\n') {
            cr--;
        }
        cr++;
        *cr = 0;

        char *sp = strchr (str, ' ');
        if (!sp) {
            continue;
        }

        *sp = 0;
        const char *item = sp + 1;

        if (!strcmp (str, "title")) {
            scriptableItemSetPropertyValueForKey(preset, item, "name");
        }
        else {
            scriptableItemSetPropertyValueForKey(preset, item, str);
        }
    }

    // The user interface needs a name. The converter plugin uses the same one.
    if (!scriptableItemPropertyValueForKey(preset, "name")) {
        scriptableItemSetPropertyValueForKey(preset, "Untitled", "name");
    }

    err = 0;

error:
    if (fp) {
        fclose (fp);
    }
    return err;
}

static const char *
valueForKeyOrDefault (scriptableItem_t *item, const char *key, const char *def) {
    return scriptableItemPropertyValueForKey(item, key) ?: def;
}

static int
scriptableEncoderPresetSaveAtPath(scriptableItem_t *item, const char *path) {
    char target[PATH_MAX];
    char temp_path[PATH_MAX];
    if (platform_resolve_link (path, target, sizeof (target)) != 0
        || platform_temp_path_for (target, ".tmp", temp_path, sizeof (temp_path)) != 0) {
        return -1;
    }

    FILE *fp = fopen (temp_path, "w+b");
    if (!fp) {
        return -1;
    }

    fprintf (fp, "title %s\n", scriptableItemPropertyValueForKey(item, "name"));
    // a new preset has none of these values yet
    fprintf (fp, "ext %s\n", valueForKeyOrDefault(item, "ext", ""));
    fprintf (fp, "encoder %s\n", valueForKeyOrDefault(item, "encoder", ""));
    fprintf (fp, "method %s\n", valueForKeyOrDefault(item, "method", "0"));
    fprintf (fp, "id3v2_version %s\n", valueForKeyOrDefault(item, "id3v2_version", "0"));
    fprintf (fp, "tag_id3v2 %s\n", valueForKeyOrDefault(item, "tag_id3v2", "0"));
    fprintf (fp, "tag_id3v1 %s\n", valueForKeyOrDefault(item, "tag_id3v1", "0"));
    fprintf (fp, "tag_apev2 %s\n", valueForKeyOrDefault(item, "tag_apev2", "0"));
    fprintf (fp, "tag_flac %s\n", valueForKeyOrDefault(item, "tag_flac", "0"));
    fprintf (fp, "tag_oggvorbis %s\n", valueForKeyOrDefault(item, "tag_oggvorbis", "0"));
    fprintf (fp, "tag_mp4 %s\n", valueForKeyOrDefault(item, "tag_mp4", "0"));

    // the disk can be full
    int err = ferror (fp);
    if (fclose (fp) != 0) {
        err = 1;
    }

    if (!err && !rename(temp_path, target)) {
        return 0;
    }

    (void)unlink (temp_path);

    return -1;
}

static int
getEncoderPresetFullPathName (const char *fname, char *path, size_t size) {
    int res = snprintf (path, size, "%s/presets/encoders/%s", deadbeef->get_system_dir (DDB_SYS_DIR_CONFIG), fname);
    return res < size ? 0 : -1;
}


static int
scriptableEncoderPresetSave(scriptableItem_t *item) {
    const char *presetName = scriptableItemPropertyValueForKey (item, "name");
    if (!presetName) {
        return -1;
    }

    char fname[PATH_MAX];
    if (snprintf (fname, sizeof (fname), "%s.txt", presetName) >= sizeof (fname)) {
        return -1;
    }

    char path[PATH_MAX];
    if (getEncoderPresetFullPathName (fname, path, sizeof (path)) < 0) {
        return -1;
    }

    // Renamed: move the file, and replace its contents afterwards, so that there's a complete file at any time.
    // Deleting the old file after saving the new one could delete the new one, if the file system takes both names for
    // the same (upper and lower case).
    const char *savedName = scriptableItemSavedName(item);
    if (savedName && strcmp (savedName, presetName)) {
        char savedPath[PATH_MAX];
        if (snprintf (fname, sizeof (fname), "%s.txt", savedName) < sizeof (fname)
            && !getEncoderPresetFullPathName (fname, savedPath, sizeof (savedPath))
            && !rename (savedPath, path)) {
            scriptableItemSetSavedName(item, presetName);
        }
    }

    // In a new profile there's no folder for the presets.
    // Not made from the path of the file: the title of a loaded preset can have a slash, which must not create more folders.
    char folder[PATH_MAX];
    if (snprintf (folder, sizeof (folder), "%s/presets/encoders", deadbeef->get_system_dir (DDB_SYS_DIR_CONFIG)) < sizeof (folder)) {
        scriptableCreateFolder (folder);
    }

    int res = scriptableEncoderPresetSaveAtPath(item, path);
    if (!res) {
        scriptableItemSetSavedName(item, presetName);
    }
    return res;
}

static int
scriptableEncoderUpdateItem (scriptableItem_t *item) {
    return scriptableItemSave (item);
}

scriptableItem_t *
scriptableEncoderRoot (scriptableItem_t *scriptableRoot) {
    scriptableItem_t *encoderRoot = scriptableItemSubItemForName (scriptableRoot, "Encoder Presets");
    if (!encoderRoot) {
        encoderRoot = scriptableItemAlloc();
        scriptableItemFlagsSet(encoderRoot, SCRIPTABLE_FLAG_IS_LIST | SCRIPTABLE_FLAG_CAN_RENAME);
        scriptableItemSetOverrides(encoderRoot, &scriptableRootCallbacks);
        scriptableItemSetPropertyValueForKey(encoderRoot, "Encoder Presets", "name");
        scriptableItemAddSubItem(scriptableRoot, encoderRoot);
    }
    return encoderRoot;
}

static int
scriptableEncoderDelete (scriptableItem_t *item) {
    // Not the "name" property: a preset with this name can have a file which belongs to another item
    const char *name = scriptableItemSavedName(item);
    if (!name) {
        return -1;
    }

    char fname[PATH_MAX];
    if (snprintf (fname, sizeof (fname), "%s.txt", name) >= sizeof (fname)) {
        return -1;
    }

    char path[PATH_MAX];
    if (getEncoderPresetFullPathName (fname, path, sizeof (path)) < 0) {
        return -1;
    }

    int res = unlink (path);
    if (!res) {
        scriptableItemSetSavedName(item, NULL);
    }
    return res;
}

static int
scriptableEncoderRootRemoveSubItem (scriptableItem_t *item, scriptableItem_t *subItem) {
    return scriptableEncoderDelete (subItem);
}

void
scriptableEncoderLoadPresets (scriptableItem_t *scriptableRoot) {
    scriptableItem_t *root = scriptableEncoderRoot(scriptableRoot);
    scriptableItemFlagsAdd(root, SCRIPTABLE_FLAG_IS_LOADING);

    char path[PATH_MAX];
    if (snprintf (path, sizeof (path), "%s/presets/encoders", deadbeef->get_system_dir (DDB_SYS_DIR_CONFIG)) < 0) {
        path[0] = 0;
    }

    char syspath[PATH_MAX];
    if (snprintf (syspath, sizeof (syspath), "%s/convpresets", deadbeef->get_system_dir (DDB_SYS_DIR_PLUGIN_RESOURCES)) < 0) {
        syspath[0] = 0;
    }

    const char *preset_dirs[] = {
        syspath, path, NULL
    };

    for (int di = 0; preset_dirs[di]; di++) {
        const char *presetspath = preset_dirs[di];
        struct dirent **namelist = NULL;
        int n = scandir (presetspath, &namelist, scandir_preset_filter, dirent_alphasort);
        int i;
        for (i = 0; i < n; i++) {
            char s[PATH_MAX];
            if (snprintf (s, sizeof (s), "%s/%s", presetspath, namelist[i]->d_name) > 0){

                scriptableItem_t *preset = scriptableEncoderCreateBlankPreset ();
                scriptableItemFlagsAdd(preset, SCRIPTABLE_FLAG_IS_LOADING);
                if (scriptableItemLoadEncoderPreset (preset, namelist[i]->d_name, s)) {
                    scriptableItemFree (preset);
                }
                else {
                    if (di == 0) {
                        scriptableItemFlagsAdd(preset, SCRIPTABLE_FLAG_IS_READONLY);
                    }
                    else {
                        // the title in the file can differ from the file name
                        char name[PATH_MAX];
                        snprintf (name, sizeof (name), "%s", namelist[i]->d_name);
                        *strrchr (name, '.') = 0; // scandir_preset_filter lets only names with an extension through
                        const char *title = scriptableItemPropertyValueForKey(preset, "name");
                        if (title && !strcasecmp (title, name)) {
                            scriptableItemSetSavedName(preset, name);
                        }
                    }
                    scriptableItemAddSubItem(root, preset);
                }
                scriptableItemFlagsRemove(preset, SCRIPTABLE_FLAG_IS_LOADING);
            }
        }
        for (i = 0; i < n; i++) {
            free (namelist[i]);
        }
        free (namelist);
        namelist = NULL;
    }

    scriptableItemFlagsRemove(root, SCRIPTABLE_FLAG_IS_LOADING);
}

void
scriptableEncoderPresetToConverterEncoderPreset (scriptableItem_t *item, ddb_encoder_preset_t *encoder_preset) {
    memset (encoder_preset, 0, sizeof (ddb_encoder_preset_t));
    encoder_preset->ext = strdup (valueForKeyOrDefault(item, "ext", ""));
    encoder_preset->encoder = strdup (valueForKeyOrDefault(item, "encoder", ""));
    encoder_preset->method = atoi (valueForKeyOrDefault(item, "method", "0"));
    encoder_preset->tag_id3v2 = atoi (valueForKeyOrDefault(item, "tag_id3v2", "0"));
    encoder_preset->tag_id3v1 = atoi (valueForKeyOrDefault(item, "tag_id3v1", "0"));
    encoder_preset->tag_apev2 = atoi (valueForKeyOrDefault(item, "tag_apev2", "0"));
    encoder_preset->tag_flac = atoi (valueForKeyOrDefault(item, "tag_flac", "0"));
    encoder_preset->tag_oggvorbis = atoi (valueForKeyOrDefault(item, "tag_oggvorbis", "0"));
    encoder_preset->tag_mp4 = atoi (valueForKeyOrDefault(item, "tag_mp4", "0"));
    encoder_preset->id3v2_version = atoi (valueForKeyOrDefault(item, "id3v2_version", "0"));
}
