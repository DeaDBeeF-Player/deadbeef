/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2019 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#include <string.h>
#include <stdlib.h>
#include "eqpreset.h"
#include "platformfile.h"
#include <deadbeef/deadbeef.h>

extern DB_functions_t *deadbeef;

static ddb_dsp_context_t *
get_supereq (void) {
    ddb_dsp_context_t *dsp = deadbeef->streamer_get_dsp_chain ();
    while (dsp) {
        if (!strcmp (dsp->plugin->plugin.id, "supereq")) {
            return dsp;
        }
        dsp = dsp->next;
    }

    return NULL;
}

int
eq_preset_save (const char *fname) {
    ddb_dsp_context_t *eq = get_supereq ();
    if (!eq) {
        return -1;
    }

    // the old preset is replaced when the new one is complete
    char target[PLATFORM_PATH_MAX];
    char tempfile[PLATFORM_PATH_MAX];
    if (platform_resolve_link (fname, target, sizeof (target)) != 0
        || platform_temp_path_for (target, ".tmp", tempfile, sizeof (tempfile)) != 0
        || (platform_path_exists (target) && !platform_may_replace_file (target))) {
        return -1;
    }
    FILE *fp = fopen (tempfile, "w+b");
    if (!fp) {
        return -1;
    }

    char fv[100];
    float v;
    for (int i = 0; i < 18; i++) {
        eq->plugin->get_param (eq, i+1, fv, sizeof (fv));
        v = (float)atof (fv);
        fprintf (fp, "%f\n", v);
    }
    eq->plugin->get_param (eq, 0, fv, sizeof (fv));
    v = (float)atof (fv);
    fprintf (fp, "%f\n", v);

    // the disk can be full
    int err = ferror (fp);
    if (fclose (fp) != 0) {
        err = 1;
    }
    if (!err) {
        platform_copy_permissions (target, tempfile);
        err = rename (tempfile, target);
    }
    if (err) {
        platform_unlink (tempfile);
    }
    return err ? -1 : 0;
}

int
eq_preset_load (const char *fname, float *preamp, float values[18]) {
    FILE *fp = fopen (fname, "rt");
    if (fp) {
        int i = 0;
        while (i < 19) {
            char tmp[20];
            char *out = fgets (tmp, sizeof (tmp), fp);
            if (!out) {
                break;
            }
            float val = (float)atof (tmp);
            if (i == 18) {
                *preamp = val;
            }
            else {
                values[i] = val;
            }
            i++;
        }
        fclose (fp);
        if (i != 19) {
            return -1;
        }
    }
    return 0;
}

int
eq_preset_load_fb2k (const char *fname, float values[18]) {
    FILE *fp = fopen (fname, "rt");
    if (fp) {
        int i = 0;
        while (i < 18) {
            char tmp[20];
            char *out = fgets (tmp, sizeof (tmp), fp);
            if (!out) {
                break;
            }
            values[i] = (float)atoi (tmp);
            i++;
        }
        fclose (fp);
        if (i != 18) {
            return -1;
        }
    }
    return 0;
}
