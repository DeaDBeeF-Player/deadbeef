/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2023 Oleksiy Yakovenko and other contributors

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

#include <stdio.h>
#include <stdlib.h>
#include "../../../shared/localization.h"
#include "../../../shared/scriptable/scriptable_localized.h"
#include "gtkScriptable.h"

char *
gtkScriptableEditDialogTitleForItem(scriptableItem_t *item) {
    char *name = scriptableItemLocalizedFormattedName(item);
    char *title = calloc (1, 1000);
    snprintf (title, 1000, _("Edit %s"), name);
    free (name);
    return title;
}
