/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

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

// The part of GObject which gobjcache.c uses, so that it can be tested without GLib. GObjectCacheTests.cpp has the
// functions.

#ifndef fake_glib_object_h
#define fake_glib_object_h

typedef void *gpointer;
typedef unsigned int guint;
typedef int gboolean;

#ifndef TRUE
#    define TRUE 1
#    define FALSE 0
#endif

typedef struct {
    void *g_class;
} GTypeInstance;

typedef struct {
    GTypeInstance g_type_instance;
    guint ref_count;
} GObject;

#define G_IS_OBJECT(obj) ((obj) != NULL && ((GObject *)(obj))->ref_count > 0)

#ifdef __cplusplus
extern "C" {
#endif

gpointer
g_object_ref (gpointer obj);

void
g_object_unref (gpointer obj);

#ifdef __cplusplus
}
#endif

#endif /* fake_glib_object_h */
