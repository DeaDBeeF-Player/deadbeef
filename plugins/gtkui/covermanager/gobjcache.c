/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2021 Oleksiy Yakovenko and other contributors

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

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "gobjcache.h"

typedef struct {
    char *key;
    uint64_t last_use; // the value of use_counter when the item was used
    GObject *obj;
    size_t cost;
} gobj_cache_item_t;

typedef struct gobj_cache_impl_s {
    gobj_cache_item_t *items;
    int count;
    size_t max_total_cost;
    size_t total_cost;
    uint64_t use_counter;
} gobj_cache_impl_t;

/// Using this for getting gobject reference count when debugging
guint
gobj_get_refc (gpointer ptr) {
    struct _GObject {
        GTypeInstance  g_type_instance;
        guint          ref_count;
    };

    struct _GObject *gobj = (struct _GObject *)ptr;
    return gobj->ref_count;
}

void
gobj_ref (gpointer obj) {
    assert (G_IS_OBJECT(obj));
    g_object_ref (obj);
}

void
gobj_unref (gpointer obj) {
    assert (G_IS_OBJECT(obj));
    g_object_unref(obj);
}

static void
gobj_cache_item_deinit (gobj_cache_impl_t *impl, gobj_cache_item_t *item) {
    free (item->key);
    item->key = NULL;
    if (item->obj) {
        gobj_unref(item->obj);
    }
    item->obj = NULL;
    impl->total_cost -= item->cost;
    item->cost = 0;
}

gobj_cache_t
gobj_cache_new (int max_object_count, size_t max_total_cost) {
    assert (max_object_count);
    gobj_cache_impl_t *impl = calloc (1, sizeof (gobj_cache_impl_t));
    impl->items = calloc (max_object_count, sizeof (gobj_cache_item_t));
    impl->count = max_object_count;
    impl->max_total_cost = max_total_cost;
    return impl;
}

void
gobj_cache_free (gobj_cache_t restrict cache) {
    gobj_cache_impl_t *impl = cache;

    for (int i = 0; i < impl->count; i++) {
        if (impl->items[i].key != NULL) {
            gobj_cache_item_deinit (impl, &impl->items[i]);
        }
    }
    free (impl->items);
    impl->items = NULL;

    free (impl);
}

void
gobj_cache_set (gobj_cache_t restrict cache, const char * restrict key, GObject *obj, size_t cost) {
    if (key == NULL) {
        return;
    }
    gobj_cache_impl_t *impl = cache;

    // Before the removal, which could release the last reference to the same object
    if (obj) {
        gobj_ref(obj);
    }

    gobj_cache_remove (cache, key);

    if (cost > impl->max_total_cost) {
        if (obj) {
            gobj_unref (obj);
        }
        return;
    }

    // Drop the items which were not used for the longest time, until there is a free one and the cost fits
    gobj_cache_item_t *unused;
    for (;;) {
        unused = NULL;
        gobj_cache_item_t *oldest = NULL;
        for (int i = 0; i < impl->count; i++) {
            gobj_cache_item_t *item = &impl->items[i];
            if (item->key == NULL) {
                unused = item;
            }
            else if (oldest == NULL || item->last_use < oldest->last_use) {
                oldest = item;
            }
        }
        if (oldest == NULL || (unused != NULL && impl->total_cost + cost <= impl->max_total_cost)) {
            break;
        }
        gobj_cache_item_deinit (impl, oldest);
    }

    unused->last_use = ++impl->use_counter;
    unused->key = strdup (key);
    unused->obj = obj;
    unused->cost = cost;
    impl->total_cost += cost;
}

static gobj_cache_item_t *
_gobj_cache_get_int (gobj_cache_t cache, const char *key) {
    if (key == NULL) {
        return NULL;
    }

    gobj_cache_impl_t *impl = cache;

    for (int i = 0; i < impl->count; i++) {
        gobj_cache_item_t *item = &impl->items[i];
        if (item->key != NULL && !strcmp (item->key, key)) {
            return item;
        }
    }
    return NULL;
}

gboolean
gobj_cache_try_get (gobj_cache_t cache, const char *key, GObject **out_obj) {
    gobj_cache_item_t *item = _gobj_cache_get_int (cache, key);
    if (!item) {
        if (out_obj != NULL) {
            *out_obj = NULL;
        }
        return FALSE;
    }
    item->last_use = ++cache->use_counter;
    if (out_obj != NULL) {
        if (item->obj) {
            gobj_ref (item->obj);
        }
        *out_obj = item->obj;
    }
    return TRUE;
}

GObject *
gobj_cache_get (gobj_cache_t cache, const char *key) {
    GObject *obj = NULL;
    gobj_cache_try_get (cache, key, &obj);
    return obj;
}

void
gobj_cache_remove (gobj_cache_t cache, const char *key) {
    gobj_cache_item_t *item = _gobj_cache_get_int (cache, key);
    if (item != NULL) {
        gobj_cache_item_deinit (cache, item);
    }
}

void
gobj_cache_remove_all (gobj_cache_t cache) {
    gobj_cache_impl_t *impl = cache;

    for (int i = 0; i < impl->count; i++) {
        gobj_cache_item_t *item = &impl->items[i];
        gobj_cache_item_deinit (impl, item);
    }
}
