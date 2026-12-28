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

// Call it, and use the result, under pl_lock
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
eq_get_enabled (void) {
    int enabled = -1;
    deadbeef->pl_lock ();
    ddb_dsp_context_t *eq = get_supereq ();
    if (eq) {
        enabled = eq->enabled ? 1 : 0;
    }
    deadbeef->pl_unlock ();
    return enabled;
}

int
eq_set_enabled (int enabled) {
    deadbeef->pl_lock ();
    ddb_dsp_context_t *eq = get_supereq ();
    if (eq) {
        eq->enabled = enabled ? 1 : 0;
    }
    deadbeef->pl_unlock ();
    return eq ? 0 : -1;
}

int
eq_get_params (int first, int count, float *values) {
    deadbeef->pl_lock ();
    ddb_dsp_context_t *eq = get_supereq ();
    if (eq) {
        for (int i = 0; i < count; i++) {
            char s[100];
            eq->plugin->get_param (eq, first + i, s, sizeof (s));
            values[i] = (float)atof (s);
        }
    }
    deadbeef->pl_unlock ();
    return eq ? 0 : -1;
}

int
eq_set_params (int first, int count, const float *values) {
    deadbeef->pl_lock ();
    ddb_dsp_context_t *eq = get_supereq ();
    if (eq) {
        for (int i = 0; i < count; i++) {
            char s[100];
            snprintf (s, sizeof (s), "%f", values[i]);
            eq->plugin->set_param (eq, first + i, s);
        }
    }
    deadbeef->pl_unlock ();
    return eq ? 0 : -1;
}

int
eq_preset_save (const char *fname) {
    // read before the file is written, which must not happen under the lock
    float params[EQ_PARAM_COUNT];
    if (eq_get_params (0, EQ_PARAM_COUNT, params) != 0) {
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

    for (int i = 1; i < EQ_PARAM_COUNT; i++) {
        fprintf (fp, "%f\n", params[i]);
    }
    fprintf (fp, "%f\n", params[0]);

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
